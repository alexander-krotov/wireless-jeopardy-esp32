#pragma once
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

// Single WS2812 indicator LED with simple blink patterns.
// Driven by the Adafruit NeoPixel library (GRB order, 800 kHz).
class RgbLed {
 public:
  enum class Pattern : uint8_t {
    Solid,
    BlinkSlow,    // 1 Hz
    BlinkFast,    // ~8 Hz
    DoubleFlash,  // two short flashes every 1.5 s
  };

  // Colours as 0xRRGGBB
  static constexpr uint32_t OFF    = 0x000000;
  static constexpr uint32_t RED    = 0xFF0000;
  static constexpr uint32_t GREEN  = 0x00FF00;
  static constexpr uint32_t BLUE   = 0x0000FF;
  static constexpr uint32_t YELLOW = 0xFFA000;
  static constexpr uint32_t ORANGE = 0xFF4000;
  static constexpr uint32_t WHITE  = 0xFFFFFF;

  // brightness 0..255 scales every colour (WS2812 at full power is blinding).
  explicit RgbLed(uint8_t pin, uint8_t brightness = 64)
      : m_pixel(1, pin, NEO_GRB + NEO_KHZ800), m_brightness(brightness) {}

  void begin();
  void set(uint32_t rgb, Pattern p = Pattern::Solid);
  void off() { set(OFF); }
  void setBrightness(uint8_t b) { m_brightness = b; m_written = UINT32_MAX; }
  void update();  // call every loop; only writes to the LED when the output changes

 private:
  void write(uint32_t rgb);

  Adafruit_NeoPixel m_pixel;
  uint8_t           m_brightness;
  uint32_t          m_color   = OFF;
  Pattern           m_pattern = Pattern::Solid;
  uint32_t          m_written = UINT32_MAX;
};
