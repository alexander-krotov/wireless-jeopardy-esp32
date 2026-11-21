#pragma once
#include <Arduino.h>

#include "QuizProtocol.h"

// Game flow:
//   IDLE --START--> RUNNING --first buzz--> ANSWERING
//                      |
//                      +----time out----> TIMEOUT
//   START from ANSWERING / TIMEOUT begins a new round; RESET always -> IDLE.
class GameStateMachine {
 public:
  void begin(uint32_t answerTimeMs);

  void start();
  void reset();
  // Returns true if this buzz won the round.
  bool buzz(uint8_t playerId, uint8_t roundId, uint32_t reactionUs);
  void update();  // handles the timer

  quiz::GameState state() const { return m_state; }
  uint8_t  winner() const { return m_winner; }
  uint8_t  roundId() const { return m_round; }
  uint32_t remainingMs() const;
  uint32_t answerTimeMs() const { return m_answerTimeMs; }
  void     setAnswerTimeMs(uint32_t ms) { m_answerTimeMs = ms; }

  // True once after every state change (triggers broadcast / redraw).
  bool consumeChanged();

 private:
  void setState(quiz::GameState s);

  quiz::GameState m_state        = quiz::GameState::Idle;
  uint8_t         m_round        = 0;
  uint8_t         m_winner       = 0;
  uint32_t        m_answerTimeMs = 0;
  uint32_t        m_startedMs    = 0;
  bool            m_changed      = true;
};
