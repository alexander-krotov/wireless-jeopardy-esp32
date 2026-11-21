#pragma once
#include <Arduino.h>
#include <Wire.h>

// CH32V003 co-processor used as IO expander on the Waveshare
// ESP32-C5-Touch-LCD-3.5: LCD/touch reset, peripheral power, backlight PWM.
// Register protocol from the Waveshare demo code (Apache-2.0).
class BoardIO {
 public:
  bool begin(TwoWire& wire);  // also starts the shared I2C bus
  bool setOutput(uint8_t exioPin, bool level);
  bool setBacklight(uint8_t percent);  // 0..100
  void resetLcd();
  void resetTouch();
  bool ready() const { return m_ready; }

 private:
  bool writeReg(uint8_t reg, uint8_t value);
  void pulseReset(uint8_t exioPin);

  TwoWire* m_wire   = nullptr;
  uint8_t  m_output = 0;
  bool     m_ready  = false;
};
