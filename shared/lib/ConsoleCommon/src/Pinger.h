#pragma once
#include <Arduino.h>

#include "Battery.h"
#include "EspNowLink.h"
#include "QuizProtocol.h"

// Sends PING messages (alive + battery) to the base at a random interval
// between QuizConfig::PING_INTERVAL_MIN_MS and PING_INTERVAL_MAX_MS.
class Pinger {
 public:
  Pinger(EspNowLink& link, Battery& battery, quiz::Role role, uint8_t id)
      : m_link(link), m_battery(battery), m_role(role), m_id(id) {}

  void begin();   // schedules the first ping shortly after boot
  void update();  // call every loop
  void sendNow();

  // Send pings unicast to this MAC (nullptr = broadcast, the default). Unicast
  // frames get a link-level ACK, reported through EspNowLink::sendResult().
  void setTarget(const uint8_t* mac);

 private:
  void scheduleNext(uint32_t minMs, uint32_t maxMs);

  EspNowLink& m_link;
  Battery&    m_battery;
  quiz::Role  m_role;
  uint8_t     m_id;
  uint32_t    m_lastMs     = 0;
  uint32_t    m_intervalMs = 0;
  uint8_t     m_target[6]  = {};
  bool        m_unicast    = false;
};
