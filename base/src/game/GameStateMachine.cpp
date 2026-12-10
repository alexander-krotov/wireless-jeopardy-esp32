#include "GameStateMachine.h"

#include "QuizConfig.h"

using quiz::GameState;

void GameStateMachine::begin(uint32_t answerTimeMs) {
  m_answerTimeMs = answerTimeMs;
  reset();
}

void GameStateMachine::start() {
  if (m_state == GameState::Running) {
    Serial.println("[game] START ignored: timer already running");
    return;
  }
  if (m_state == GameState::Answering) {
    Serial.println("[game] START ignored: player number on screen");
    return;
  }
  m_round++;
  m_winner     = 0;
  m_falseStart = false;
  setState(GameState::Running);
  Serial.printf("[game] round %u started (%lu ms)\n", m_round, (unsigned long)m_answerTimeMs);
}

void GameStateMachine::reset() {
  m_winner     = 0;
  m_falseStart = false;
  setState(GameState::Idle);
  Serial.println("[game] reset");
}

GameStateMachine::PressResult GameStateMachine::press(uint8_t playerId, uint32_t pressedAtUs) {
  if (playerId < 1 || playerId > QuizConfig::MAX_PLAYERS) return PressResult::Ignored;

  // Signed difference: how long after the current state began the press happened.
  int32_t sinceStateUs = (int32_t)(pressedAtUs - m_stateSinceUs);
  // Pressed before this state began (copy delayed in the air or in a queue):
  // it belonged to an earlier state, so it cannot win or false-start this one.
  if (sinceStateUs < 0) return PressResult::Ignored;

  bool falseStart;
  switch (m_state) {
    case GameState::Running:
      falseStart = false;
      break;
    case GameState::Timeout:
      if (sinceStateUs < (int32_t)(TIMEOUT_GRACE_MS * 1000)) return PressResult::Ignored;
      falseStart = true;  // no timer running
      break;
    case GameState::Idle:
      falseStart = true;
      break;
    default:
      return PressResult::Ignored;  // someone already has the floor
  }

  // First press to arrive wins. TODO: optionally wait a few ms and pick the
  // earliest pressedAtUs for extra fairness.
  m_winner     = playerId;
  m_falseStart = falseStart;
  if (falseStart) Serial.printf("[game] player %u FALSE START\n", playerId);
  else Serial.printf("[game] player %u pressed first (reaction %ld ms)\n", playerId, (long)(sinceStateUs / 1000));
  setState(GameState::Answering);
  return falseStart ? PressResult::FalseStart : PressResult::Won;
}

void GameStateMachine::update() {
  uint32_t inState = millis() - m_stateSinceMs;
  if (m_state == GameState::Running && inState >= m_answerTimeMs) {
    setState(GameState::Timeout);
    Serial.println("[game] time out");
  } else if (m_state == GameState::Timeout && inState >= TIMEOUT_DISPLAY_MS) {
    Serial.println("[game] time up display over");
    reset();
  } else if (m_state == GameState::Answering && inState >= ANSWER_DISPLAY_MS) {
    Serial.println("[game] answer display over");
    reset();
  }
}

uint32_t GameStateMachine::remainingMs() const {
  if (m_state != GameState::Running) return 0;
  uint32_t elapsed = millis() - m_stateSinceMs;
  return elapsed >= m_answerTimeMs ? 0 : m_answerTimeMs - elapsed;
}

bool GameStateMachine::consumeChanged() {
  bool c    = m_changed;
  m_changed = false;
  return c;
}

void GameStateMachine::setState(GameState s) {
  m_state        = s;
  m_stateSinceMs = millis();
  m_stateSinceUs = micros();
  m_changed      = true;
}
