#include "Display.h"

#include <Wire.h>
#include <esp_heap_caps.h>
#include <lvgl.h>

#include "hw/BoardIO.h"
#include "hw/Ft6336.h"
#include "hw/St7796.h"
#include "pins.h"

namespace {
constexpr size_t   BUF_LINES          = 40;
constexpr size_t   BUF_PIXELS         = LCD_WIDTH * BUF_LINES;
constexpr uint32_t RENDER_INTERVAL_MS = 30;

BoardIO            s_io;
St7796             s_lcd;
Ft6336             s_touch;
lv_disp_draw_buf_t s_drawBuf;
lv_disp_drv_t      s_dispDrv;
lv_indev_drv_t     s_indevDrv;

// Called from the SPI DMA ISR when a flush transfer completed.
void onLcdDone(void* ctx) { lv_disp_flush_ready(static_cast<lv_disp_drv_t*>(ctx)); }

void flushCb(lv_disp_drv_t* drv, const lv_area_t* a, lv_color_t* px) {
  size_t bytes = (size_t)(a->x2 - a->x1 + 1) * (a->y2 - a->y1 + 1) * sizeof(lv_color_t);
  if (!s_lcd.drawArea(a->x1, a->y1, a->x2, a->y2, px, bytes)) {
    Serial.println("[display] LCD transfer failed");
    lv_disp_flush_ready(drv);
  }
}

void touchCb(lv_indev_drv_t*, lv_indev_data_t* data) {
  static uint16_t lastX = 0, lastY = 0;
  uint16_t        x, y;
  if (s_touch.read(x, y)) {
    // Native portrait touch frame -> rotated UI frame (matches St7796 MADCTL).
    switch (LCD_ROTATION & 3) {
      case 0: lastX = x;                        lastY = y;                         break;
      case 1: lastX = y;                        lastY = LCD_PANEL_WIDTH - 1 - x;   break;
      case 2: lastX = LCD_PANEL_WIDTH - 1 - x;  lastY = LCD_PANEL_HEIGHT - 1 - y;  break;
      case 3: lastX = LCD_PANEL_HEIGHT - 1 - y; lastY = x;                         break;
    }
    data->state = LV_INDEV_STATE_PR;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
  data->point.x = lastX;
  data->point.y = lastY;
}
}  // namespace

bool Display::begin(const SettingsActions& actions) {
  if (!s_io.begin(Wire)) {
    Serial.println("[display] IO expander (CH32V003) not responding");
    return false;
  }
  s_io.setBacklight(0);

  // Reset touch and LCD before configuring the panel (same order as the BSP).
  s_io.resetTouch();
  s_touch.begin(Wire);
  s_io.resetLcd();

  lv_init();
  lv_disp_drv_init(&s_dispDrv);
  if (!s_lcd.begin(onLcdDone, &s_dispDrv)) return false;

  auto* buf1 = (lv_color_t*)heap_caps_malloc(BUF_PIXELS * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  auto* buf2 = (lv_color_t*)heap_caps_malloc(BUF_PIXELS * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  if (!buf1 || !buf2) {
    Serial.println("[display] draw buffer allocation failed");
    return false;
  }
  lv_disp_draw_buf_init(&s_drawBuf, buf1, buf2, BUF_PIXELS);
  s_dispDrv.hor_res  = LCD_WIDTH;
  s_dispDrv.ver_res  = LCD_HEIGHT;
  s_dispDrv.flush_cb = flushCb;
  s_dispDrv.draw_buf = &s_drawBuf;
  lv_disp_drv_register(&s_dispDrv);

  if (s_touch.ready()) {
    lv_indev_drv_init(&s_indevDrv);
    s_indevDrv.type    = LV_INDEV_TYPE_POINTER;
    s_indevDrv.read_cb = touchCb;
    lv_indev_drv_register(&s_indevDrv);
  }

  m_screen.create(showSettings, this);
  m_settings.create(actions, showGame, this);
  lv_scr_load(m_screen.screen());
  lv_refr_now(nullptr);
  s_io.setBacklight(100);

  Serial.printf("[display] ready, PSRAM %u KB free\n", (unsigned)(ESP.getFreePsram() / 1024));
  m_ok = true;
  return true;
}

void Display::render(const GameStateMachine& game, const ConsoleManager& consoles, const Settings& settings) {
  if (!m_ok || millis() - m_lastRenderMs < RENDER_INTERVAL_MS) return;
  m_lastRenderMs = millis();

  ScreenModel m;
  m.state        = game.state();
  m.round        = game.roundId();
  m.winner       = game.winner();
  m.falseStart   = game.falseStart();
  m.p1WasFirst   = game.p1WasFirst();
  m.p1AheadMs    = game.p1AheadMs();
  m.remainingMs  = game.remainingMs();
  m.answerTimeMs = game.answerTimeMs();
  m.masterOnline  = consoles.isMasterOnline();
  m.masterBattery = consoles.master().batteryPercent;
  m.masterLowBatt = consoles.master().flags & quiz::PING_FLAG_LOW_BATT;
  for (uint8_t i = 1; i <= QuizConfig::MAX_PLAYERS; i++) {
    auto& p   = m.players[i - 1];
    p.online  = consoles.isPlayerOnline(i);
    p.battery = consoles.player(i).batteryPercent;
    p.lowBatt = consoles.player(i).flags & quiz::PING_FLAG_LOW_BATT;
  }
  m_screen.update(m);
  SettingsModel sm;
  sm.answerTimeMs   = settings.answerTimeMs();
  sm.startBeep      = settings.startBeep();
  sm.countdownBeeps = settings.countdownBeeps();
  sm.numberBeeps    = settings.numberBeeps();
  sm.handicapMs     = settings.handicapMs();
  m_settings.update(sm);
  // A round started from the master console: get back to the game.
  if (m.state == quiz::GameState::Running && lv_scr_act() == m_settings.screen()) lv_scr_load(m_screen.screen());
}

void Display::showSettings(void* ctx) { lv_scr_load(static_cast<Display*>(ctx)->m_settings.screen()); }

void Display::showGame(void* ctx) { lv_scr_load(static_cast<Display*>(ctx)->m_screen.screen()); }

void Display::update() {
  if (m_ok) lv_timer_handler();
}
