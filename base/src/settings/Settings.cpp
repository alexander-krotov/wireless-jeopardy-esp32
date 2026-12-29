#include "Settings.h"

#include <Arduino.h>

#include "QuizConfig.h"

void Settings::begin() {
  m_prefs.begin("quiz", false);
  m_answerTimeMs   = constrain(m_prefs.getUInt("answerMs", QuizConfig::DEFAULT_ANSWER_TIME_MS),
                               MIN_ANSWER_TIME_MS, MAX_ANSWER_TIME_MS);
  m_startBeep      = m_prefs.getBool("startBeep", true);
  m_countdownBeeps = min<uint8_t>(m_prefs.getUChar("cdBeeps", 3), MAX_COUNTDOWN_BEEPS);
  m_numberBeeps    = m_prefs.getBool("numBeeps", true);
  m_handicapMs     = min<uint32_t>(m_prefs.getUInt("handicapMs", 0), MAX_HANDICAP_MS);
}

void Settings::setAnswerTimeMs(int32_t ms) {
  m_answerTimeMs = (uint32_t)constrain(ms, (int32_t)MIN_ANSWER_TIME_MS, (int32_t)MAX_ANSWER_TIME_MS);
  m_prefs.putUInt("answerMs", m_answerTimeMs);
  Serial.printf("[settings] answer time %lu ms\n", (unsigned long)m_answerTimeMs);
}

void Settings::setStartBeep(bool on) {
  m_startBeep = on;
  m_prefs.putBool("startBeep", on);
  Serial.printf("[settings] start beep %s\n", on ? "on" : "off");
}

void Settings::setCountdownBeeps(int32_t n) {
  m_countdownBeeps = (uint8_t)constrain(n, (int32_t)0, (int32_t)MAX_COUNTDOWN_BEEPS);
  m_prefs.putUChar("cdBeeps", m_countdownBeeps);
  Serial.printf("[settings] countdown beeps %u\n", m_countdownBeeps);
}

void Settings::setNumberBeeps(bool on) {
  m_numberBeeps = on;
  m_prefs.putBool("numBeeps", on);
  Serial.printf("[settings] player number beeps %s\n", on ? "on" : "off");
}

void Settings::setHandicapMs(int32_t ms) {
  m_handicapMs = (uint32_t)constrain(ms, (int32_t)0, (int32_t)MAX_HANDICAP_MS);
  m_prefs.putUInt("handicapMs", m_handicapMs);
  Serial.printf("[settings] P1 handicap %lu ms\n", (unsigned long)m_handicapMs);
}
