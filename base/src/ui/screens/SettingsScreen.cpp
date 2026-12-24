#include "SettingsScreen.h"

#include "Widgets.h"
#include "pins.h"

using namespace ui;

namespace {
constexpr int M = 8, ROW_H = 56, ROW_GAP = 6;
constexpr int BTN_W = 64, BTN_H = 44, VALUE_W = 80;
}  // namespace

void SettingsScreen::create(const SettingsActions& actions, BackCallback onBack, void* ctx) {
  m_actions = actions;
  m_onBack  = onBack;
  m_ctx     = ctx;
  m_scr     = makeScreen();

  // ---- Header: back button + title ----
  lv_obj_t* header = makeBox(m_scr, 0, 0, LCD_WIDTH, HEADER_H, COLOR_HEADER, 0);
  lv_obj_t* back   = makeButton(header, LV_SYMBOL_LEFT " Back", 96, HEADER_H - 8, &lv_font_montserrat_14,
                                onBackButton, this);
  lv_obj_align(back, LV_ALIGN_LEFT_MID, 4, 0);
  lv_obj_t* title = makeLabel(header, &lv_font_montserrat_20, COLOR_TEXT);
  lv_label_set_text(title, "SETTINGS");
  lv_obj_center(title);

  // ---- Rows ----
  m_timeValue = makeStepper(makeRow(0, "Answer time"), onTimeButton, 1000);

  lv_obj_t* row = makeRow(1, "Start beep");
  m_startBeep   = lv_switch_create(row);
  lv_obj_set_size(m_startBeep, 80, 40);
  lv_obj_set_style_bg_color(m_startBeep, lv_color_hex(COLOR_BUTTON), LV_PART_MAIN);
  lv_obj_align(m_startBeep, LV_ALIGN_RIGHT_MID, -8 - (BTN_W + VALUE_W + BTN_W - 80) / 2, 0);
  lv_obj_add_event_cb(m_startBeep, onStartBeepSwitch, LV_EVENT_VALUE_CHANGED, this);

  m_countdownValue = makeStepper(makeRow(2, "Countdown beeps"), onCountdownButton, 1);
  m_handicapValue  = makeStepper(makeRow(3, "P1 handicap"), onHandicapButton, 500);

  m_first = true;
}

lv_obj_t* SettingsScreen::makeRow(int index, const char* name) {
  lv_obj_t* row = makeBox(m_scr, M, HEADER_H + M + index * (ROW_H + ROW_GAP), LCD_WIDTH - 2 * M, ROW_H,
                          COLOR_HEADER, 12);
  lv_obj_t* l = makeLabel(row, &lv_font_montserrat_20, COLOR_TEXT);
  lv_label_set_text(l, name);
  lv_obj_align(l, LV_ALIGN_LEFT_MID, 14, 0);
  return row;
}

// "-  value  +" on the right of a row; returns the value label.
lv_obj_t* SettingsScreen::makeStepper(lv_obj_t* row, lv_event_cb_t cb, int32_t step) {
  lv_obj_t* plus = makeButton(row, "+", BTN_W, BTN_H, &lv_font_montserrat_28, cb, this);
  lv_obj_set_user_data(plus, (void*)(intptr_t)step);
  lv_obj_align(plus, LV_ALIGN_RIGHT_MID, -8, 0);

  lv_obj_t* value = makeLabel(row, &lv_font_montserrat_20, COLOR_TEXT);
  lv_obj_set_width(value, VALUE_W);
  lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align_to(value, plus, LV_ALIGN_OUT_LEFT_MID, 0, 0);

  lv_obj_t* minus = makeButton(row, "-", BTN_W, BTN_H, &lv_font_montserrat_28, cb, this);
  lv_obj_set_user_data(minus, (void*)(intptr_t)-step);
  lv_obj_align_to(minus, value, LV_ALIGN_OUT_LEFT_MID, 0, 0);
  return value;
}

void SettingsScreen::update(const SettingsModel& m) {
  if (m_first || m.answerTimeMs != m_last.answerTimeMs)
    lv_label_set_text_fmt(m_timeValue, "%lu s", (unsigned long)(m.answerTimeMs / 1000));
  if (m_first || m.startBeep != m_last.startBeep) {
    if (m.startBeep) lv_obj_add_state(m_startBeep, LV_STATE_CHECKED);
    else lv_obj_clear_state(m_startBeep, LV_STATE_CHECKED);
  }
  if (m_first || m.countdownBeeps != m_last.countdownBeeps) {
    if (m.countdownBeeps) lv_label_set_text_fmt(m_countdownValue, "%u", m.countdownBeeps);
    else lv_label_set_text(m_countdownValue, "off");
  }
  if (m_first || m.handicapMs != m_last.handicapMs) {
    if (m.handicapMs) lv_label_set_text_fmt(m_handicapValue, "%lu.%lu s", (unsigned long)(m.handicapMs / 1000),
                                            (unsigned long)(m.handicapMs % 1000 / 100));
    else lv_label_set_text(m_handicapValue, "off");
  }
  m_last  = m;
  m_first = false;
}

// Step buttons carry their signed step in the user data.
static int32_t stepOf(lv_event_t* e) { return (int32_t)(intptr_t)lv_obj_get_user_data(lv_event_get_target(e)); }

void SettingsScreen::onTimeButton(lv_event_t* e) {
  auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
  if (self->m_actions.changeAnswerTime) self->m_actions.changeAnswerTime(stepOf(e));
}

void SettingsScreen::onCountdownButton(lv_event_t* e) {
  auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
  if (self->m_actions.changeCountdownBeeps) self->m_actions.changeCountdownBeeps(stepOf(e));
}

void SettingsScreen::onHandicapButton(lv_event_t* e) {
  auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
  if (self->m_actions.changeHandicap) self->m_actions.changeHandicap(stepOf(e));
}

void SettingsScreen::onStartBeepSwitch(lv_event_t* e) {
  auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
  bool  on   = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
  if (self->m_actions.setStartBeep) self->m_actions.setStartBeep(on);
}

void SettingsScreen::onBackButton(lv_event_t* e) {
  auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(e));
  if (self->m_onBack) self->m_onBack(self->m_ctx);
}
