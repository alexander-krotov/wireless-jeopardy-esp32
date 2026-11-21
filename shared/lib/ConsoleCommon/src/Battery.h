#pragma once
#include <Arduino.h>

// LiPo battery measurement through an ADC pin behind a voltage divider.
// Pass pin = -1 if the battery is not wired to an ADC: readings report "unknown".
class Battery {
 public:
  Battery(int adcPin, float dividerRatio, uint16_t emptyMv = 3300, uint16_t fullMv = 4200, uint16_t lowMv = 3500);

  void begin();
  void sample();  // call periodically; keeps a smoothed value

  bool     known() const { return m_pin >= 0 && m_mv > 0; }
  uint16_t millivolts() const { return m_mv; }  // 0 = unknown
  uint8_t  percent() const;                     // 0xFF = unknown
  bool     isLow() const { return known() && m_mv < m_lowMv; }
  bool     isCharging() const;                  // TODO: wire a charge-status pin if available

 private:
  int      m_pin;
  float    m_ratio;
  uint16_t m_emptyMv, m_fullMv, m_lowMv;
  uint16_t m_mv = 0;
};
