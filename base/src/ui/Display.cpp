#include "Display.h"

#include "pins.h"

void Display::begin() {
  // TODO: init LCD controller, backlight (PIN_LCD_BL), touch controller, LVGL.
  Serial.println("[display] stub display initialised");
}

void Display::update() {
  // TODO: lv_timer_handler(), touch input (settings screen, answer time, ...)
}

void Display::render(const GameStateMachine& game, const ConsoleManager& consoles) {
  uint32_t sec    = (game.remainingMs() + 999) / 1000;
  uint8_t  online = consoles.isMasterOnline() ? 0x80 : 0;
  for (uint8_t i = 1; i <= QuizConfig::MAX_PLAYERS; i++)
    if (consoles.isPlayerOnline(i)) online |= 1 << (i - 1);

  if (game.state() == m_lastState && sec == m_lastSecond && online == m_lastOnline) return;
  m_lastState  = game.state();
  m_lastSecond = sec;
  m_lastOnline = online;

  // Stub output - replace with real screens.
  Serial.printf("[display] %-9s round=%u", quiz::toString(game.state()), game.roundId());
  if (game.state() == quiz::GameState::Running) Serial.printf(" time=%lus", (unsigned long)sec);
  if (game.winner()) Serial.printf(" WINNER=player %u", game.winner());
  Serial.print("  consoles:");
  for (uint8_t i = 1; i <= QuizConfig::MAX_PLAYERS; i++)
    Serial.printf(" P%u%c", i, consoles.isPlayerOnline(i) ? '+' : '-');
  Serial.printf(" M%c\n", consoles.isMasterOnline() ? '+' : '-');
}
