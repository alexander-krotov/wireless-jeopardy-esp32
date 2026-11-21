#pragma once
#include <Arduino.h>
#include <Wire.h>

// FT6336 capacitive touch controller (single-point use).
// Coordinates map 1:1 to the 320x480 portrait display.
class Ft6336 {
 public:
  bool begin(TwoWire& wire);  // shared I2C bus must already be started
  // Returns true while the panel is touched; fills x/y.
  bool read(uint16_t& x, uint16_t& y);
  bool ready() const { return m_ready; }

 private:
  bool readRegs(uint8_t reg, uint8_t* data, size_t len);

  TwoWire* m_wire  = nullptr;
  bool     m_ready = false;
};
