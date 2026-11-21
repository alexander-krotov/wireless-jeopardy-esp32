#include "Battery.h"

#include "QuizProtocol.h"

Battery::Battery(int adcPin, float dividerRatio, uint16_t emptyMv, uint16_t fullMv, uint16_t lowMv)
    : m_pin(adcPin), m_ratio(dividerRatio), m_emptyMv(emptyMv), m_fullMv(fullMv), m_lowMv(lowMv) {}

void Battery::begin() {
  if (m_pin < 0) return;
  analogSetPinAttenuation(m_pin, ADC_11db);
  sample();
}

void Battery::sample() {
  if (m_pin < 0) return;
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(m_pin);
  uint16_t mv = (uint16_t)((sum / 8) * m_ratio);
  m_mv        = m_mv == 0 ? mv : (uint16_t)((m_mv * 3 + mv) / 4);  // simple smoothing
}

uint8_t Battery::percent() const {
  if (!known()) return quiz::BATTERY_PERCENT_UNKNOWN;
  if (m_mv <= m_emptyMv) return 0;
  if (m_mv >= m_fullMv) return 100;
  return (uint8_t)((uint32_t)(m_mv - m_emptyMv) * 100 / (m_fullMv - m_emptyMv));
}

bool Battery::isCharging() const { return false; }
