#pragma once
#include "comm/ConsoleManager.h"
#include "game/GameStateMachine.h"

// Main display. Currently a stub that renders to Serial; replace the
// implementation with the LCD/touch driver (e.g. LVGL screens in ui/screens/).
class Display {
 public:
  void begin();
  // Redraw for the current game state (called every loop; redraws only on change).
  void render(const GameStateMachine& game, const ConsoleManager& consoles);
  // Touch handling / LVGL tick.
  void update();

 private:
  uint32_t        m_lastSecond = UINT32_MAX;
  quiz::GameState m_lastState  = quiz::GameState::Idle;
  uint8_t         m_lastOnline = 0xFF;
};
