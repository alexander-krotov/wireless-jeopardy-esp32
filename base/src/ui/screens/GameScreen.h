#pragma once
#include <lvgl.h>

#include "QuizConfig.h"
#include "QuizProtocol.h"

// Everything the main screen shows, snapshotted from game + consoles.
struct ScreenModel {
  quiz::GameState state        = quiz::GameState::Idle;
  uint8_t         round        = 0;
  uint8_t         winner       = 0;
  bool            falseStart   = false;  // winner pressed before the timer started
  uint32_t        remainingMs  = 0;
  uint32_t        answerTimeMs = 0;
  bool            masterOnline = false;
  uint8_t         masterBattery = quiz::BATTERY_PERCENT_UNKNOWN;
  bool            masterLowBatt = false;
  struct Player {
    bool    online  = false;
    uint8_t battery = quiz::BATTERY_PERCENT_UNKNOWN;
    bool    lowBatt = false;
  } players[QuizConfig::MAX_PLAYERS];
};

// Landscape 480x320 main screen:
//   header (title, round, master status + battery)
//   left: main panel coloured by game state (READY / countdown / winner / TIME UP)
//   right: four player tiles (colour, online, battery) in a 2x2 grid,
//          answer-time setting with - / + touch buttons below them
class GameScreen {
 public:
  using TimeChangeCallback = void (*)(int32_t deltaMs);

  void create(TimeChangeCallback onTimeChange);
  void update(const ScreenModel& m);

  static lv_color_t playerColor(uint8_t playerId);

 private:
  void updateMain(const ScreenModel& m);
  void updateTiles(const ScreenModel& m);
  static void onButton(lv_event_t* e);

  TimeChangeCallback m_onTimeChange = nullptr;

  lv_obj_t* m_roundLabel  = nullptr;
  lv_obj_t* m_masterChip  = nullptr;
  lv_obj_t* m_masterLabel = nullptr;
  lv_obj_t* m_panel       = nullptr;
  lv_obj_t* m_title       = nullptr;
  lv_obj_t* m_big         = nullptr;
  lv_obj_t* m_sub         = nullptr;
  lv_obj_t* m_note        = nullptr;  // small note under m_sub ("false start")
  lv_obj_t* m_bar         = nullptr;
  lv_obj_t* m_timeRow     = nullptr;
  lv_obj_t* m_timeLabel   = nullptr;
  lv_obj_t* m_tiles[QuizConfig::MAX_PLAYERS]      = {};
  lv_obj_t* m_tileBattery[QuizConfig::MAX_PLAYERS] = {};

  ScreenModel m_last;
  bool        m_first = true;
};
