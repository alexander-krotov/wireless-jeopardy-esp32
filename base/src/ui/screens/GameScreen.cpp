#include "GameScreen.h"

#include <Arduino.h>

#include "pins.h"

using quiz::GameState;

namespace {
constexpr uint32_t COLOR_BG      = 0x0B1622;
constexpr uint32_t COLOR_HEADER  = 0x15283A;
constexpr uint32_t COLOR_IDLE    = 0x1F3B57;
constexpr uint32_t COLOR_RUNNING = 0x1B5E20;
constexpr uint32_t COLOR_TIMEOUT = 0x7F1D1D;
constexpr uint32_t COLOR_OFFLINE = 0x37424D;
constexpr uint32_t COLOR_TEXT    = 0xFFFFFF;
constexpr uint32_t COLOR_MUTED   = 0x9FB3C8;

constexpr uint32_t PLAYER_COLORS[QuizConfig::MAX_PLAYERS] = {
    0xE53935,  // P1 red
    0x1E88E5,  // P2 blue
    0xFDD835,  // P3 yellow
    0x8E24AA,  // P4 purple
};

// Big numbers: Montserrat 48 scaled 2x (LVGL transform zoom, 256 = 1x).
constexpr uint16_t BIG_ZOOM = 512;
constexpr int      BIG_W = 140, BIG_H = 60;

// Black text on light player colours (yellow), white otherwise.
lv_color_t textOn(uint32_t bg) {
  uint32_t r = (bg >> 16) & 0xFF, g = (bg >> 8) & 0xFF, b = bg & 0xFF;
  return (r * 299 + g * 587 + b * 114) / 1000 > 150 ? lv_color_black() : lv_color_white();
}

lv_obj_t* makeLabel(lv_obj_t* parent, const lv_font_t* font, uint32_t color) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  return l;
}

lv_obj_t* makeButton(lv_obj_t* parent, const char* text, intptr_t delta, lv_event_cb_t cb, void* user) {
  lv_obj_t* b = lv_btn_create(parent);
  lv_obj_set_size(b, 64, 44);
  lv_obj_set_style_radius(b, 10, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(0x2E4A66), 0);
  lv_obj_set_user_data(b, (void*)delta);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
  lv_obj_t* l = makeLabel(b, &lv_font_montserrat_28, COLOR_TEXT);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  return b;
}

lv_obj_t* makeBox(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color, int radius) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}
}  // namespace

lv_color_t GameScreen::playerColor(uint8_t id) {
  if (id < 1 || id > QuizConfig::MAX_PLAYERS) return lv_color_hex(COLOR_OFFLINE);
  return lv_color_hex(PLAYER_COLORS[id - 1]);
}

void GameScreen::create(TimeChangeCallback onTimeChange) {
  m_onTimeChange = onTimeChange;
  lv_obj_t* scr  = lv_scr_act();
  lv_obj_set_style_bg_color(scr, lv_color_hex(COLOR_BG), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  // Landscape 480x320:
  //   header across the top (y 0..40)
  //   left:  main state panel
  //   right: 2x2 player tiles, answer-time setting below them
  constexpr int HEADER_H = 40, M = 8;
  constexpr int PANEL_X = M, PANEL_Y = HEADER_H + M, PANEL_W = 304, PANEL_H = LCD_HEIGHT - PANEL_Y - M;
  constexpr int SIDE_X = PANEL_X + PANEL_W + M, SIDE_W = LCD_WIDTH - SIDE_X - M;
  constexpr int TILE_GAP = 8, TILE_W = (SIDE_W - TILE_GAP) / 2, TILE_H = 84;
  constexpr int TIME_Y = PANEL_Y + 2 * TILE_H + 2 * TILE_GAP, TIME_H = LCD_HEIGHT - TIME_Y - M;

  // ---- Header ----
  lv_obj_t* header = makeBox(scr, 0, 0, LCD_WIDTH, HEADER_H, COLOR_HEADER, 0);
  lv_obj_t* title  = makeLabel(header, &lv_font_montserrat_20, COLOR_TEXT);
  lv_label_set_text(title, "QUIZ");
  lv_obj_align(title, LV_ALIGN_LEFT_MID, 12, 0);

  m_roundLabel = makeLabel(header, &lv_font_montserrat_14, COLOR_MUTED);
  lv_obj_align(m_roundLabel, LV_ALIGN_CENTER, -10, 0);

  m_masterChip = makeBox(header, 0, 0, 124, 28, COLOR_OFFLINE, 14);
  lv_obj_align(m_masterChip, LV_ALIGN_RIGHT_MID, -8, 0);
  m_masterLabel = makeLabel(m_masterChip, &lv_font_montserrat_14, COLOR_TEXT);
  lv_label_set_text(m_masterLabel, "MASTER");
  lv_obj_center(m_masterLabel);

  // ---- Main state panel ----
  m_panel = makeBox(scr, PANEL_X, PANEL_Y, PANEL_W, PANEL_H, COLOR_IDLE, 18);

  m_title = makeLabel(m_panel, &lv_font_montserrat_28, COLOR_TEXT);
  lv_obj_align(m_title, LV_ALIGN_TOP_MID, 0, 14);

  m_big = makeLabel(m_panel, &lv_font_montserrat_48, COLOR_TEXT);
  lv_obj_set_size(m_big, BIG_W, BIG_H);
  lv_obj_set_style_text_align(m_big, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_transform_pivot_x(m_big, BIG_W / 2, 0);
  lv_obj_set_style_transform_pivot_y(m_big, BIG_H / 2, 0);
  lv_obj_set_style_transform_zoom(m_big, BIG_ZOOM, 0);
  lv_obj_align(m_big, LV_ALIGN_CENTER, 0, -4);

  m_sub = makeLabel(m_panel, &lv_font_montserrat_20, COLOR_TEXT);
  lv_obj_align(m_sub, LV_ALIGN_BOTTOM_MID, 0, -38);

  // Shares the space of the progress bar, which is hidden while answering.
  m_note = makeLabel(m_panel, &lv_font_montserrat_14, COLOR_TEXT);
  lv_label_set_text(m_note, "");
  lv_obj_align(m_note, LV_ALIGN_BOTTOM_MID, 0, -14);

  m_bar = lv_bar_create(m_panel);
  lv_obj_set_size(m_bar, PANEL_W - 40, 12);
  lv_obj_align(m_bar, LV_ALIGN_BOTTOM_MID, 0, -16);
  lv_bar_set_range(m_bar, 0, 1000);
  lv_obj_set_style_bg_color(m_bar, lv_color_hex(0x0D2E10), LV_PART_MAIN);
  lv_obj_set_style_bg_color(m_bar, lv_color_hex(0x76FF03), LV_PART_INDICATOR);

  // ---- Answer time setting: label on top, - / + below ----
  m_timeRow = makeBox(scr, SIDE_X, TIME_Y, SIDE_W, TIME_H, COLOR_HEADER, 12);
  m_timeLabel = makeLabel(m_timeRow, &lv_font_montserrat_20, COLOR_TEXT);
  lv_obj_align(m_timeLabel, LV_ALIGN_TOP_MID, 0, 6);
  lv_obj_t* minus = makeButton(m_timeRow, "-", -1000, onButton, this);
  lv_obj_align(minus, LV_ALIGN_BOTTOM_LEFT, 6, -6);
  lv_obj_t* plus = makeButton(m_timeRow, "+", 1000, onButton, this);
  lv_obj_align(plus, LV_ALIGN_BOTTOM_RIGHT, -6, -6);

  // ---- Player tiles, 2 x 2 ----
  for (uint8_t i = 0; i < QuizConfig::MAX_PLAYERS; i++) {
    int       x = SIDE_X + (i % 2) * (TILE_W + TILE_GAP);
    int       y = PANEL_Y + (i / 2) * (TILE_H + TILE_GAP);
    lv_obj_t* t = makeBox(scr, x, y, TILE_W, TILE_H, COLOR_OFFLINE, 12);
    lv_obj_set_style_border_color(t, lv_color_white(), 0);
    lv_obj_set_style_border_width(t, 0, 0);
    lv_obj_t* name = makeLabel(t, &lv_font_montserrat_28, COLOR_TEXT);
    lv_label_set_text_fmt(name, "P%u", i + 1);
    lv_obj_align(name, LV_ALIGN_TOP_MID, 0, 10);
    m_tileBattery[i] = makeLabel(t, &lv_font_montserrat_14, COLOR_TEXT);
    lv_obj_align(m_tileBattery[i], LV_ALIGN_BOTTOM_MID, 0, -10);
    m_tiles[i] = t;
  }

  m_first = true;
}

void GameScreen::onButton(lv_event_t* e) {
  auto*    self  = static_cast<GameScreen*>(lv_event_get_user_data(e));
  intptr_t delta = (intptr_t)lv_obj_get_user_data(lv_event_get_target(e));
  if (self->m_onTimeChange) self->m_onTimeChange((int32_t)delta);
}

void GameScreen::update(const ScreenModel& m) {
  const ScreenModel& p = m_last;

  if (m_first || m.round != p.round) {
    if (m.round) lv_label_set_text_fmt(m_roundLabel, "Round %u", m.round);
    else lv_label_set_text(m_roundLabel, "");
  }
  if (m_first || m.masterOnline != p.masterOnline || m.masterBattery != p.masterBattery ||
      m.masterLowBatt != p.masterLowBatt) {
    lv_obj_set_style_bg_color(m_masterChip, lv_color_hex(m.masterOnline ? 0x2E7D32 : COLOR_OFFLINE), 0);
    if (!m.masterOnline || m.masterBattery == quiz::BATTERY_PERCENT_UNKNOWN) lv_label_set_text(m_masterLabel, "MASTER");
    else lv_label_set_text_fmt(m_masterLabel, "MASTER %s%u%%", m.masterLowBatt ? "! " : "", m.masterBattery);
    lv_obj_center(m_masterLabel);
  }
  if (m_first || m.answerTimeMs != p.answerTimeMs) {
    lv_label_set_text_fmt(m_timeLabel, "Time: %lu s", (unsigned long)(m.answerTimeMs / 1000));
  }
  if (m_first || m.state != p.state) {
    // Answer time can only be changed between rounds.
    if (m.state == GameState::Running) lv_obj_add_flag(m_timeRow, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(m_timeRow, LV_OBJ_FLAG_HIDDEN);
  }

  updateMain(m);
  updateTiles(m);

  m_last  = m;
  m_first = false;
}

void GameScreen::updateMain(const ScreenModel& m) {
  const ScreenModel& p            = m_last;
  bool               stateChanged =
      m_first || m.state != p.state || m.winner != p.winner || m.falseStart != p.falseStart;

  if (stateChanged) {
    uint32_t bg = COLOR_IDLE;
    switch (m.state) {
      case GameState::Idle:
        bg = COLOR_IDLE;
        lv_label_set_text(m_title, "READY");
        lv_label_set_text(m_big, "?");
        lv_label_set_text(m_sub, "Waiting for START");
        break;
      case GameState::Running:
        bg = COLOR_RUNNING;
        lv_label_set_text(m_title, "BUZZ NOW!");
        lv_label_set_text(m_sub, "");
        break;
      case GameState::Answering:
        bg = m.winner ? PLAYER_COLORS[m.winner - 1] : COLOR_IDLE;
        lv_label_set_text(m_title, "PLAYER");
        lv_label_set_text_fmt(m_big, "%u", m.winner);
        lv_label_set_text(m_sub, "answers");
        break;
      case GameState::Timeout:
        bg = COLOR_TIMEOUT;
        lv_label_set_text(m_title, "TIME UP");
        lv_label_set_text(m_big, "0");
        lv_label_set_text(m_sub, "Nobody buzzed");
        break;
    }
    lv_obj_set_style_bg_color(m_panel, lv_color_hex(bg), 0);
    lv_color_t fg = textOn(bg);
    lv_obj_set_style_text_color(m_title, fg, 0);
    lv_obj_set_style_text_color(m_big, fg, 0);
    lv_obj_set_style_text_color(m_sub, fg, 0);
    lv_obj_set_style_text_color(m_note, fg, 0);
    bool falseStart = m.state == GameState::Answering && m.falseStart;
    lv_label_set_text(m_note, falseStart ? "false start" : "");
    if (m.state == GameState::Running) lv_obj_clear_flag(m_bar, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(m_bar, LV_OBJ_FLAG_HIDDEN);
  }

  if (m.state == GameState::Running) {
    uint32_t sec     = (m.remainingMs + 999) / 1000;
    uint32_t prevSec = (p.remainingMs + 999) / 1000;
    if (stateChanged || sec != prevSec) lv_label_set_text_fmt(m_big, "%lu", (unsigned long)sec);
    int32_t v = m.answerTimeMs ? (int32_t)((uint64_t)m.remainingMs * 1000 / m.answerTimeMs) : 0;
    lv_bar_set_value(m_bar, v, LV_ANIM_OFF);
  }
}

void GameScreen::updateTiles(const ScreenModel& m) {
  for (uint8_t i = 0; i < QuizConfig::MAX_PLAYERS; i++) {
    const auto& n = m.players[i];
    const auto& o = m_last.players[i];
    bool winnerChanged = m_first || (m.winner == i + 1) != (m_last.winner == i + 1) || m.state != m_last.state;
    if (!(m_first || n.online != o.online || n.battery != o.battery || n.lowBatt != o.lowBatt || winnerChanged))
      continue;

    uint32_t bg = n.online ? PLAYER_COLORS[i] : COLOR_OFFLINE;
    lv_obj_set_style_bg_color(m_tiles[i], lv_color_hex(bg), 0);
    lv_obj_set_style_text_color(m_tiles[i], textOn(bg), 0);
    lv_obj_set_style_text_color(m_tileBattery[i], textOn(bg), 0);
    lv_obj_set_style_text_color(lv_obj_get_child(m_tiles[i], 0), textOn(bg), 0);

    bool isWinner = m.state == GameState::Answering && m.winner == i + 1;
    lv_obj_set_style_border_width(m_tiles[i], isWinner ? 4 : 0, 0);

    if (!n.online) lv_label_set_text(m_tileBattery[i], "offline");
    else if (n.battery == quiz::BATTERY_PERCENT_UNKNOWN) lv_label_set_text(m_tileBattery[i], "online");
    else lv_label_set_text_fmt(m_tileBattery[i], "%s%u%%", n.lowBatt ? "! " : "", n.battery);
  }
}
