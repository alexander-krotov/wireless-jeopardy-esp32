#include "Leds.h"

using P = RgbLed::Pattern;

void Leds::setMode(Mode m) {
  m_mode = m;
  switch (m) {
    case Mode::Off:    m_led.off(); break;
    case Mode::Armed:  m_led.set(RgbLed::GREEN); break;
    case Mode::Buzzed: m_led.set(RgbLed::RED, P::BlinkFast); break;
    case Mode::Winner: m_led.set(RgbLed::RED); break;
    case Mode::Lost:   m_led.set(0x200800); break;  // dim orange
    case Mode::NoLink: m_led.set(RgbLed::BLUE, P::BlinkSlow); break;
  }
}
