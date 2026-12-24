#pragma once
#include <lvgl.h>

#include <stdint.h>

// Settings screen: header with a back button, then one row per setting.
// Currently only the answer time (- / + in 1 s steps).
class SettingsScreen {
 public:
  using TimeChangeCallback = void (*)(int32_t deltaMs);
  using BackCallback       = void (*)(void* ctx);

  void create(TimeChangeCallback onTimeChange, BackCallback onBack, void* ctx);
  void update(uint32_t answerTimeMs);
  lv_obj_t* screen() const { return m_scr; }

 private:
  static void onTimeButton(lv_event_t* e);
  static void onBackButton(lv_event_t* e);

  TimeChangeCallback m_onTimeChange = nullptr;
  BackCallback       m_onBack       = nullptr;
  void*              m_ctx          = nullptr;

  lv_obj_t* m_scr       = nullptr;
  lv_obj_t* m_timeValue = nullptr;
  uint32_t  m_lastTimeMs = UINT32_MAX;
};
