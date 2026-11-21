#pragma once
#include <Arduino.h>

// Debounced push button. Call update() as often as possible from loop().
// pressedAtUs() returns the micros() timestamp of the *first* edge of the
// press, so debouncing does not add latency to the recorded press time.
class Button {
 public:
  explicit Button(uint8_t pin, bool activeLow = true, uint32_t debounceMs = 30);

  void begin();
  void update();

  bool     pressed();          // true once per press (consumes the event)
  bool     isDown() const { return m_stableDown; }
  uint32_t pressedAtUs() const { return m_pressedAtUs; }

 private:
  bool readRaw() const;

  uint8_t  m_pin;
  bool     m_activeLow;
  uint32_t m_debounceMs;

  bool     m_lastRaw      = false;
  bool     m_stableDown   = false;
  bool     m_event        = false;
  uint32_t m_lastChangeMs = 0;
  uint32_t m_edgeUs       = 0;
  uint32_t m_pressedAtUs  = 0;
};
