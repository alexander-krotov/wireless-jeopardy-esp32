#include "Ft6336.h"

#include "pins.h"

bool Ft6336::readRegs(uint8_t reg, uint8_t* data, size_t len) {
  m_wire->beginTransmission(TOUCH_I2C_ADDR);
  m_wire->write(reg);
  if (m_wire->endTransmission(false) != 0) return false;
  if (m_wire->requestFrom((uint8_t)TOUCH_I2C_ADDR, (uint8_t)len) != len) return false;
  for (size_t i = 0; i < len; i++) data[i] = m_wire->read();
  return true;
}

bool Ft6336::begin(TwoWire& wire) {
  m_wire = &wire;
  pinMode(PIN_TOUCH_INT, INPUT);
  m_wire->beginTransmission(TOUCH_I2C_ADDR);
  m_ready = m_wire->endTransmission() == 0;
  Serial.println(m_ready ? "[touch] FT6336 found" : "[touch] FT6336 not found at 0x38");
  return m_ready;
}

bool Ft6336::read(uint16_t& x, uint16_t& y) {
  if (!m_ready) return false;
  uint8_t d[5];
  // 0x02: number of touch points, 0x03..0x06: first point XH, XL, YH, YL
  if (!readRegs(0x02, d, sizeof d)) return false;
  if ((d[0] & 0x0F) == 0) return false;
  uint16_t rx = ((d[1] & 0x0F) << 8) | d[2];
  uint16_t ry = ((d[3] & 0x0F) << 8) | d[4];
  if (rx >= LCD_PANEL_WIDTH || ry >= LCD_PANEL_HEIGHT) return false;
  x = rx;
  y = ry;
  return true;
}
