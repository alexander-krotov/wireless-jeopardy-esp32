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
  bool            p1WasFirst   = false;  // P1 pressed first but was held back by the handicap
  uint32_t        p1AheadMs    = 0;      // by how much P1 was first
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
//          settings button below them
class GameScreen {
 public:
  using SettingsCallback = void (*)(void* ctx);

  void create(SettingsCallback onSettings, void* ctx);
  void update(const ScreenModel& m);
  lv_obj_t* screen() const { return m_scr; }

  static lv_color_t playerColor(uint8_t playerId);

 private:
  void updateMain(const ScreenModel& m);
  void updateTiles(const ScreenModel& m);
  static void onSettingsButton(lv_event_t* e);

  SettingsCallback m_onSettings = nullptr;
  void*            m_ctx        = nullptr;

  lv_obj_t* m_scr         = nullptr;

  lv_obj_t* m_roundLabel  = nullptr;
  lv_obj_t* m_masterChip  = nullptr;
  lv_obj_t* m_masterLabel = nullptr;
  lv_obj_t* m_panel       = nullptr;
  lv_obj_t* m_title       = nullptr;
  lv_obj_t* m_big         = nullptr;
  lv_obj_t* m_sub         = nullptr;
  lv_obj_t* m_note        = nullptr;  // small note under m_sub (false start, P1 was first)
  lv_obj_t* m_bar         = nullptr;
  lv_obj_t* m_settingsBtn = nullptr;
  lv_obj_t* m_tiles[QuizConfig::MAX_PLAYERS]      = {};
  lv_obj_t* m_tileBattery[QuizConfig::MAX_PLAYERS] = {};

  ScreenModel m_last;
  bool        m_first = true;
};
