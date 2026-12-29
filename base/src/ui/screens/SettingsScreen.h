#pragma once
#include <lvgl.h>

#include <stdint.h>

// Values shown on the settings screen.
struct SettingsModel {
  uint32_t answerTimeMs   = 0;
  bool     startBeep      = false;
  uint8_t  countdownBeeps = 0;
  bool     numberBeeps    = false;
  uint32_t handicapMs     = 0;
};

// What the settings screen asks for when the user changes something.
struct SettingsActions {
  void (*changeAnswerTime)(int32_t deltaMs)   = nullptr;
  void (*setStartBeep)(bool on)               = nullptr;
  void (*changeCountdownBeeps)(int32_t delta) = nullptr;
  void (*setNumberBeeps)(bool on)             = nullptr;
  void (*changeHandicap)(int32_t deltaMs)     = nullptr;
};

// Settings screen: header with a back button, then one row per setting.
class SettingsScreen {
 public:
  using BackCallback = void (*)(void* ctx);

  void create(const SettingsActions& actions, BackCallback onBack, void* ctx);
  void update(const SettingsModel& m);
  lv_obj_t* screen() const { return m_scr; }

 private:
  lv_obj_t* makeRow(int index, const char* name);
  lv_obj_t* makeStepper(lv_obj_t* row, lv_event_cb_t cb, int32_t step);
  lv_obj_t* makeSwitch(lv_obj_t* row, lv_event_cb_t cb);
  static void onTimeButton(lv_event_t* e);
  static void onCountdownButton(lv_event_t* e);
  static void onHandicapButton(lv_event_t* e);
  static void onStartBeepSwitch(lv_event_t* e);
  static void onNumberBeepsSwitch(lv_event_t* e);
  static void onBackButton(lv_event_t* e);

  SettingsActions m_actions;
  BackCallback    m_onBack = nullptr;
  void*           m_ctx    = nullptr;

  lv_obj_t*     m_scr            = nullptr;
  lv_obj_t*     m_timeValue      = nullptr;
  lv_obj_t*     m_startBeep      = nullptr;
  lv_obj_t*     m_countdownValue = nullptr;
  lv_obj_t*     m_numberBeeps    = nullptr;
  lv_obj_t*     m_handicapValue  = nullptr;
  SettingsModel m_last;
  bool          m_first = true;
};
