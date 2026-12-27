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
  m_winner      = 0;
  m_falseStart  = false;
  m_p1WasFirst  = false;
  m_p1AheadMs   = 0;
  setState(GameState::Running);
  Serial.printf("[game] round %u started (%lu ms)\n", m_round, (unsigned long)m_answerTimeMs);
}

void GameStateMachine::reset() {
  m_winner      = 0;
  m_falseStart  = false;
  m_p1WasFirst  = false;
  m_p1AheadMs   = 0;
  setState(GameState::Idle);
  Serial.println("[game] reset");
}

GameStateMachine::PressResult GameStateMachine::press(uint8_t playerId, uint32_t pressedAtUs) {
  if (playerId < 1 || playerId > QuizConfig::MAX_PLAYERS) return PressResult::Ignored;

  if (playerId == HANDICAP_PLAYER && m_handicapMs) {
    if (m_delayedPress) return PressResult::Ignored;  // the first press is already waiting
    // Only a press that would count now is worth delaying.
    int32_t sinceStateUs = (int32_t)(pressedAtUs - m_stateSinceUs);
    if (m_state == GameState::Answering || sinceStateUs < 0) return PressResult::Ignored;
    if (m_state == GameState::Timeout && sinceStateUs < (int32_t)(TIMEOUT_GRACE_MS * 1000)) return PressResult::Ignored;
    m_delayedPress = true;
    m_delayedAtUs  = pressedAtUs;
    Serial.printf("[game] player %u press delayed by handicap %lu ms\n", playerId, (unsigned long)m_handicapMs);
    return PressResult::Delayed;
  }
  return judge(playerId, pressedAtUs);
}

GameStateMachine::PressResult GameStateMachine::judge(uint8_t playerId, uint32_t pressedAtUs) {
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
  // Another player wins while P1's earlier press is still waiting out the handicap.
  int32_t p1AheadUs = (int32_t)(pressedAtUs - m_delayedAtUs);
  m_p1WasFirst      = m_delayedPress && playerId != HANDICAP_PLAYER && p1AheadUs > 0;
  m_p1AheadMs       = m_p1WasFirst ? (uint32_t)(p1AheadUs + 500) / 1000 : 0;
  if (m_p1WasFirst)
    Serial.printf("[game] player %u was first by %lu ms (handicap)\n", HANDICAP_PLAYER, (unsigned long)m_p1AheadMs);
  if (falseStart) Serial.printf("[game] player %u FALSE START\n", playerId);
  else Serial.printf("[game] player %u pressed first (reaction %ld ms)\n", playerId, (long)(sinceStateUs / 1000));
  setState(GameState::Answering);
  return falseStart ? PressResult::FalseStart : PressResult::Won;
}

void GameStateMachine::update() {
  if (m_delayedPress && micros() - m_delayedAtUs >= m_handicapMs * 1000) {
    m_delayedPress = false;
    judge(HANDICAP_PLAYER, m_delayedAtUs);
  }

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
  if (m_delayedPress) {
    m_delayedPress = false;
    Serial.printf("[game] player %u delayed press dropped\n", HANDICAP_PLAYER);
  }
  m_state        = s;
  m_stateSinceMs = millis();
  m_stateSinceUs = micros();
  m_changed      = true;
}
