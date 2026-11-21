#include "GameStateMachine.h"

#include "QuizConfig.h"

using quiz::GameState;

void GameStateMachine::begin(uint32_t answerTimeMs) {
  m_answerTimeMs = answerTimeMs;
  reset();
}

void GameStateMachine::start() {
  m_round++;
  m_winner    = 0;
  m_startedMs = millis();
  setState(GameState::Running);
  Serial.printf("[game] round %u started (%lu ms)\n", m_round, (unsigned long)m_answerTimeMs);
}

void GameStateMachine::reset() {
  m_winner = 0;
  setState(GameState::Idle);
  Serial.println("[game] reset");
}

bool GameStateMachine::buzz(uint8_t playerId, uint8_t roundId, uint32_t reactionUs) {
  if (m_state != GameState::Running) return false;
  if (roundId != m_round) return false;  // stale packet from a previous round
  if (playerId < 1 || playerId > QuizConfig::MAX_PLAYERS) return false;

  // First packet to arrive wins. TODO: optionally collect buzzes for a few ms
  // and pick the lowest reactionUs for extra fairness.
  m_winner = playerId;
  setState(GameState::Answering);
  Serial.printf("[game] player %u buzzed first (reaction %lu us)\n", playerId, (unsigned long)reactionUs);
  return true;
}

void GameStateMachine::update() {
  if (m_state == GameState::Running && millis() - m_startedMs >= m_answerTimeMs) {
    setState(GameState::Timeout);
    Serial.println("[game] time out");
  }
}

uint32_t GameStateMachine::remainingMs() const {
  if (m_state != GameState::Running) return 0;
  uint32_t elapsed = millis() - m_startedMs;
  return elapsed >= m_answerTimeMs ? 0 : m_answerTimeMs - elapsed;
}

bool GameStateMachine::consumeChanged() {
  bool c    = m_changed;
  m_changed = false;
  return c;
}

void GameStateMachine::setState(GameState s) {
  m_state   = s;
  m_changed = true;
}
