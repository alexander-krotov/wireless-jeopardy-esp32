#pragma once
#include "comm/ConsoleManager.h"
#include "game/GameStateMachine.h"
#include "settings/Settings.h"
#include "ui/screens/GameScreen.h"
#include "ui/screens/SettingsScreen.h"

// Main display: board IO, ST7796 panel, FT6336 touch and LVGL.
class Display {
 public:
  // actions are called when the user changes something on the settings screen.
  bool begin(const SettingsActions& actions);
  // Push the current game/console state to the screen (cheap, call every loop).
  void render(const GameStateMachine& game, const ConsoleManager& consoles, const Settings& settings);
  // Run LVGL (rendering, touch input, animations). Call every loop.
  void update();

 private:
  static void showSettings(void* ctx);
  static void showGame(void* ctx);

  GameScreen     m_screen;
  SettingsScreen m_settings;
  bool       m_ok           = false;
  uint32_t   m_lastRenderMs = 0;
};
