#pragma once
#include <Arduino.h>

#include "QuizProtocol.h"

// Game flow:
//   IDLE --START--> RUNNING --first press--> ANSWERING --5 s--> IDLE
//    |                 |
//    |                 +----time out----> TIMEOUT --4 s--> IDLE
//    +--press (false start)--> ANSWERING
//   A press in IDLE or TIMEOUT (no timer running) is a false start: the player
//   still gets the floor, but falseStart() is set.
//   START from IDLE / TIMEOUT begins a new round; START while RUNNING (does not
//   restart the timer) or ANSWERING (the player number stays on screen until it
//   returns to IDLE by itself) is ignored. RESET always -> IDLE.
//
// Handicap: P1's presses take effect only after a configurable delay. Meanwhile
// the others can buzz as normal; if anything changes the state before the delay
// is over (another player wins, time out, START / RESET), P1's press is dropped.
// If another player wins although P1 pressed earlier, p1WasFirst() says so.
//
// Players send every press; this class alone decides what a press means.
// Presses are judged by when they happened (base clock), not when they arrived.
class GameStateMachine {
 public:
  // How long the answering player is shown before returning to IDLE.
  static constexpr uint32_t ANSWER_DISPLAY_MS = 5000;
  // How long TIME UP is shown before returning to IDLE by itself.
  static constexpr uint32_t TIMEOUT_DISPLAY_MS = 4000;
  // Presses right after a time out are late presses, not false starts: ignore them.
  static constexpr uint32_t TIMEOUT_GRACE_MS = 500;

  // Player whose presses are delayed by the handicap.
  static constexpr uint8_t HANDICAP_PLAYER = 1;

  enum class PressResult : uint8_t { Ignored, Won, FalseStart, Delayed };

  void begin(uint32_t answerTimeMs);

  void start();
  void reset();
  // pressedAtUs: micros() on the base clock when the button went down.
  PressResult press(uint8_t playerId, uint32_t pressedAtUs);
  void        update();  // handles the timers

  quiz::GameState state() const { return m_state; }
  uint8_t  winner() const { return m_winner; }
  bool     falseStart() const { return m_falseStart; }
  // The winner won only because of the handicap: P1 pressed first, p1AheadMs() earlier.
  bool     p1WasFirst() const { return m_p1WasFirst; }
  uint32_t p1AheadMs() const { return m_p1AheadMs; }
  uint8_t  roundId() const { return m_round; }
  uint32_t remainingMs() const;
  uint32_t answerTimeMs() const { return m_answerTimeMs; }
  void     setAnswerTimeMs(uint32_t ms) { m_answerTimeMs = ms; }
  uint32_t handicapMs() const { return m_handicapMs; }
  void     setHandicapMs(uint32_t ms) { m_handicapMs = ms; }

  // True once after every state change (triggers broadcast / redraw).
  bool consumeChanged();

 private:
  void        setState(quiz::GameState s);
  PressResult judge(uint8_t playerId, uint32_t pressedAtUs);

  quiz::GameState m_state        = quiz::GameState::Idle;
  uint8_t         m_round        = 0;
  uint8_t         m_winner       = 0;
  bool            m_falseStart   = false;
  bool            m_p1WasFirst   = false;
  uint32_t        m_p1AheadMs    = 0;
  uint32_t        m_answerTimeMs = 0;
  uint32_t        m_handicapMs   = 0;
  bool            m_delayedPress = false;  // handicap player's press waiting out the delay
  uint32_t        m_delayedAtUs  = 0;      // when that press happened
  uint32_t        m_stateSinceMs = 0;  // when the current state began
  uint32_t        m_stateSinceUs = 0;
  bool            m_changed      = true;
};
