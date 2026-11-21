#pragma once
#include <Arduino.h>

#include "RgbLed.h"

// Player console indicator (single WS2812). Maps console modes to colours.
class Leds {
 public:
  enum class Mode : uint8_t {
    Off,     // idle / round over                 -> off
    Armed,   // timer running, press now          -> green
    Buzzed,  // pressed, waiting for confirmation -> red fast blink
    Winner,  // this player buzzed first          -> red
    Lost,    // another player buzzed first       -> dim orange
    NoLink,  // no state from base for a while    -> blue slow blink
  };

  explicit Leds(uint8_t pin) : m_led(pin) {}

  void begin() { m_led.begin(); }
  void setMode(Mode m);
  Mode mode() const { return m_mode; }
  void update() { m_led.update(); }

 private:
  RgbLed m_led;
  Mode   m_mode = Mode::NoLink;
};
