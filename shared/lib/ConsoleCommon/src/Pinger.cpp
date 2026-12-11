#include "Pinger.h"

#include "QuizConfig.h"

using namespace quiz;

void Pinger::begin() {
  // First ping soon after boot (random 0..1 s so consoles powered on together
  // don't collide), so the base registers the console quickly.
  scheduleNext(0, 1000);
}

void Pinger::scheduleNext(uint32_t minMs, uint32_t maxMs) {
  m_lastMs     = millis();
  m_intervalMs = minMs + esp_random() % (maxMs - minMs + 1);
}

void Pinger::setTarget(const uint8_t* mac) {
  m_unicast = mac != nullptr;
  if (mac) memcpy(m_target, mac, 6);
}

void Pinger::update() {
  if (millis() - m_lastMs >= m_intervalMs) sendNow();
}

void Pinger::sendNow() {
  m_battery.sample();

  PingMsg m{};
  fillHeader(m.hdr, MsgType::Ping, m_role, m_id);
  m.batteryPercent = m_battery.percent();
  m.batteryMv      = m_battery.known() ? m_battery.millivolts() : BATTERY_MV_UNKNOWN;
  m.flags          = (m_battery.isCharging() ? PING_FLAG_CHARGING : 0) | (m_battery.isLow() ? PING_FLAG_LOW_BATT : 0);
  m.uptimeS        = millis() / 1000;
  if (m_unicast) m_link.sendTo(m_target, &m, sizeof m);
  else m_link.sendBroadcast(&m, sizeof m);

  scheduleNext(QuizConfig::PING_INTERVAL_MIN_MS, QuizConfig::PING_INTERVAL_MAX_MS);
}
