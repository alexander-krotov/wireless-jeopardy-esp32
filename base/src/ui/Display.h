#pragma once
#include "comm/ConsoleManager.h"
#include "game/GameStateMachine.h"
#include "ui/screens/GameScreen.h"

// Main display: board IO, ST7796 panel, FT6336 touch and LVGL.
class Display {
 public:
  // onTimeChange is called when the user taps -/+ on the answer-time setting.
  bool begin(GameScreen::TimeChangeCallback onTimeChange);
  // Push the current game/console state to the screen (cheap, call every loop).
  void render(const GameStateMachine& game, const ConsoleManager& consoles);
  // Run LVGL (rendering, touch input, animations). Call every loop.
  void update();

 private:
  GameScreen m_screen;
  bool       m_ok           = false;
  uint32_t   m_lastRenderMs = 0;
};
