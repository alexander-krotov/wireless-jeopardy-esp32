#include "Button.h"

Button::Button(uint8_t pin, bool activeLow, uint32_t debounceMs)
    : m_pin(pin), m_activeLow(activeLow), m_debounceMs(debounceMs) {}

void Button::begin() {
  pinMode(m_pin, m_activeLow ? INPUT_PULLUP : INPUT_PULLDOWN);
  m_lastRaw = m_stableDown = readRaw();
}

bool Button::readRaw() const {
  bool level = digitalRead(m_pin);
  return m_activeLow ? !level : level;
}

void Button::update() {
  bool raw = readRaw();
  if (raw != m_lastRaw) {
    m_lastRaw      = raw;
    m_lastChangeMs = millis();
    if (raw && !m_stableDown && m_edgeUs == 0) m_edgeUs = micros();
  }
  bool settled = millis() - m_lastChangeMs >= m_debounceMs;
  if (raw != m_stableDown && settled) {
    m_stableDown = raw;
    if (m_stableDown) {
      m_pressedAtUs = m_edgeUs ? m_edgeUs : micros();
      m_event       = true;
    }
    m_edgeUs = 0;
  }
  // A glitch that never settled into a press: forget its edge.
  if (!raw && !m_stableDown && settled) m_edgeUs = 0;
}

bool Button::pressed() {
  bool e  = m_event;
  m_event = false;
  return e;
}
