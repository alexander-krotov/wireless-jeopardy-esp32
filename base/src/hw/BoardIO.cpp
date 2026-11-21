#include "BoardIO.h"

#include "pins.h"

bool BoardIO::writeReg(uint8_t reg, uint8_t value) {
  m_wire->beginTransmission(EXIO_I2C_ADDR);
  m_wire->write(reg);
  m_wire->write(value);
  return m_wire->endTransmission() == 0;
}

bool BoardIO::begin(TwoWire& wire) {
  m_wire = &wire;
  m_wire->begin(PIN_I2C_SDA, PIN_I2C_SCL);
  m_wire->setClock(I2C_FREQ_HZ);

  // Same sequence as the Waveshare BSP: all outputs low, backlight off,
  // then configure TP_RST, LCD_RST and POWER as outputs.
  const uint8_t outputs = (1U << EXIO_TP_RST) | (1U << EXIO_LCD_RST) | (1U << EXIO_POWER);
  m_ready = writeReg(EXIO_REG_MODE, 0xFF) && writeReg(EXIO_REG_OUTPUT, 0x00) && writeReg(EXIO_REG_PWM, 0x00) &&
            writeReg(EXIO_REG_MODE, outputs);
  if (!m_ready) return false;

  // Reset pulse for LCD + touch, then enable peripheral power.
  m_output = (1U << EXIO_TP_RST) | (1U << EXIO_LCD_RST);
  writeReg(EXIO_REG_OUTPUT, m_output);
  delay(50);
  m_output = 0;
  writeReg(EXIO_REG_OUTPUT, m_output);
  delay(50);
  m_output = outputs;
  m_ready  = writeReg(EXIO_REG_OUTPUT, m_output);
  return m_ready;
}

bool BoardIO::setOutput(uint8_t exioPin, bool level) {
  if (!m_ready || exioPin > 7) return false;
  if (level) m_output |= (1U << exioPin);
  else m_output &= ~(1U << exioPin);
  return writeReg(EXIO_REG_OUTPUT, m_output);
}

bool BoardIO::setBacklight(uint8_t percent) {
  if (!m_ready) return false;
  if (percent > 100) percent = 100;
  return writeReg(EXIO_REG_PWM, (uint8_t)(percent * 255U / 100U));
}

void BoardIO::pulseReset(uint8_t exioPin) {
  setOutput(exioPin, true);
  delay(10);
  setOutput(exioPin, false);
  delay(20);
  setOutput(exioPin, true);
  delay(120);
}

void BoardIO::resetLcd() { pulseReset(EXIO_LCD_RST); }
void BoardIO::resetTouch() { pulseReset(EXIO_TP_RST); }
