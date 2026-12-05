#pragma once
#include <Arduino.h>

#include "RgbLed.h"

// Player console indicator (single WS2812). Maps console modes to colours.
class Leds {
 public:
  enum class Mode : uint8_t {
    Off,     // idle / timer running / another player buzzed first -> off
    Buzzed,  // press sent, no ack from base yet  -> blue fast blink
    Winner,  // this player buzzed first          -> red
    NoLink,  // no state from base for a while    -> blue slow blink
  };

  explicit Leds(uint8_t pin) : m_led(pin) {}

  void begin() { m_led.begin(); }
  void setMode(Mode m);
  Mode mode() const { return m_mode; }
  void update() { m_led.update(); }

  // TEST: blocks, blinking green for durationMs, then turns the LED off.
  void testBlinkGreen(uint32_t durationMs);

 private:
  RgbLed m_led;
  Mode   m_mode = Mode::NoLink;
};
