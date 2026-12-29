#pragma once
#include <Preferences.h>
#include <stdint.h>

// User settings of the base, persisted in NVS. Setters clamp and save.
class Settings {
 public:
  static constexpr uint32_t MIN_ANSWER_TIME_MS  = 3000;
  static constexpr uint32_t MAX_ANSWER_TIME_MS  = 60000;
  static constexpr uint8_t  MAX_COUNTDOWN_BEEPS = 10;
  static constexpr uint32_t MAX_HANDICAP_MS     = 1000;

  void begin();

  // Seconds players get to buzz in.
  uint32_t answerTimeMs() const { return m_answerTimeMs; }
  // Short beep when the timer starts.
  bool startBeep() const { return m_startBeep; }
  // Beeps at the end of the timer, the last (longer) one included; 0 = silent.
  uint8_t countdownBeeps() const { return m_countdownBeeps; }
  // Beep the answering player's number (P1 once ... P4 four times); off = one beep.
  bool numberBeeps() const { return m_numberBeeps; }
  // Delay before P1's press takes effect; 0 = none.
  uint32_t handicapMs() const { return m_handicapMs; }

  void setAnswerTimeMs(int32_t ms);
  void setStartBeep(bool on);
  void setCountdownBeeps(int32_t n);
  void setNumberBeeps(bool on);
  void setHandicapMs(int32_t ms);

 private:
  Preferences m_prefs;
  uint32_t    m_answerTimeMs   = 0;
  bool        m_startBeep      = true;
  uint8_t     m_countdownBeeps = 3;
  bool        m_numberBeeps    = true;
  uint32_t    m_handicapMs     = 0;
};
