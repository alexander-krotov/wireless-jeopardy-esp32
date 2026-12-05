#include "RgbLed.h"

void RgbLed::begin() {
  m_pixel.begin();
  m_written = UINT32_MAX;
  write(OFF);
}

void RgbLed::set(uint32_t rgb, Pattern p) {
  m_color   = rgb;
  m_pattern = p;
}

void RgbLed::update() {
  uint32_t t  = millis();
  bool     on = true;
  switch (m_pattern) {
    case Pattern::Solid:     on = true; break;
    case Pattern::BlinkSlow: on = (t / 500) % 2; break;
    case Pattern::BlinkFast: on = (t / 60) % 2; break;
    case Pattern::DoubleFlash: {
      uint32_t ph = t % 1500;
      on          = ph < 80 || (ph >= 200 && ph < 280);
      break;
    }
  }
  write(on ? m_color : OFF);
}

void RgbLed::write(uint32_t rgb) {
  if (rgb == m_written) return;
  m_written = rgb;
  uint8_t r = ((rgb >> 16) & 0xFF) * m_brightness / 255;
  uint8_t g = ((rgb >> 8) & 0xFF) * m_brightness / 255;
  uint8_t b = (rgb & 0xFF) * m_brightness / 255;
  m_pixel.setPixelColor(0, r, g, b);
  m_pixel.show();
}
