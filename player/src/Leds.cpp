#include "Leds.h"

using P = RgbLed::Pattern;

void Leds::testBlinkGreen(uint32_t durationMs) {
  uint32_t start = millis();
  while (millis() - start < durationMs) {
    bool on = ((millis() - start) / 250) % 2 == 0;  // 2 Hz: 250 ms on, 250 ms off
    m_led.set(on ? RgbLed::GREEN : RgbLed::OFF);
    m_led.update();
    delay(10);
  }
  m_led.off();
  m_led.update();
}

void Leds::setMode(Mode m) {
  m_mode = m;
  switch (m) {
    case Mode::Off:    m_led.off(); break;
    case Mode::Buzzed: m_led.set(RgbLed::BLUE, P::BlinkFast); break;
    case Mode::Winner: m_led.set(RgbLed::RED); break;
    case Mode::NoLink: m_led.set(RgbLed::BLUE, P::BlinkSlow); break;
  }
}
