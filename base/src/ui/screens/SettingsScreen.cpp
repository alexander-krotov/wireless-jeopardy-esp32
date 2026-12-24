#include "SettingsScreen.h"

#include "Widgets.h"
#include "pins.h"

using namespace ui;

void SettingsScreen::create(TimeChangeCallback onTimeChange, BackCallback onBack, void* ctx) {
  m_onTimeChange = onTimeChange;
  m_onBack       = onBack;
  m_ctx          = ctx;
  m_scr          = makeScreen();

  constexpr int M = 8;

  // ---- Header: back button + title ----
  lv_obj_t* header = makeBox(m_scr, 0, 0, LCD_WIDTH, HEADER_H, COLOR_HEADER, 0);
  lv_obj_t* back   = makeButton(header, LV_SYMBOL_LEFT " Back", 96, HEADER_H - 8, &lv_font_montserrat_14,
                                onBackButton, this);
  lv_obj_align(back, LV_ALIGN_LEFT_MID, 4, 0);
  lv_obj_t* title = makeLabel(header, &lv_font_montserrat_20, COLOR_TEXT);
  lv_label_set_text(title, "SETTINGS");
  lv_obj_center(title);

  // ---- Answer time row: name on the left, - value + on the right ----
  constexpr int ROW_H = 64, BTN_W = 64, BTN_H = 48, VALUE_W = 80;
  lv_obj_t* row = makeBox(m_scr, M, HEADER_H + M, LCD_WIDTH - 2 * M, ROW_H, COLOR_HEADER, 12);

  lv_obj_t* name = makeLabel(row, &lv_font_montserrat_20, COLOR_TEXT);
  lv_label_set_text(name, "Answer time");
  lv_obj_align(name, LV_ALIGN_LEFT_MID, 14, 0);

  lv_obj_t* plus = makeButton(row, "+", BTN_W, BTN_H, &lv_font_montserrat_28, onTimeButton, this);
  lv_obj_set_user_data(plus, (void*)(intptr_t)1000);
  lv_obj_align(plus, LV_ALIGN_RIGHT_MID, -8, 0);

  m_timeValue = makeLabel(row, &lv_font_montserrat_20, COLOR_TEXT);
  lv_obj_set_width(m_timeValue, VALUE_W);
  lv_obj_set_style_text_align(m_timeValue, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align_to(m_timeValue, plus, LV_ALIGN_OUT_LEFT_MID, 0, 0);

  lv_obj_t* minus = makeButton(row, "-", BTN_W, BTN_H, &lv_font_montserrat_28, onTimeButton, this);
  lv_obj_set_user_data(minus, (void*)(intptr_t)-1000);
  lv_obj_align_to(minus, m_timeValue, LV_ALIGN_OUT_LEFT_MID, 0, 0);

  m_lastTimeMs = UINT32_MAX;
}

void SettingsScreen::update(uint32_t answerTimeMs) {
  if (answerTimeMs == m_lastTimeMs) return;
  lv_label_set_text_fmt(m_timeValue, "%lu s", (unsigned long)(answerTimeMs / 1000));
  m_lastTimeMs = answerTimeMs;
}

void SettingsScreen::onTimeButton(lv_event_t* e) {
  auto*    self  = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
  intptr_t delta = (intptr_t)lv_obj_get_user_data(lv_event_get_target(e));
  if (self->m_onTimeChange) self->m_onTimeChange((int32_t)delta);
}

void SettingsScreen::onBackButton(lv_event_t* e) {
  auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
  if (self->m_onBack) self->m_onBack(self->m_ctx);
}
