#include "ConsoleManager.h"

#include "EspNowLink.h"

using quiz::MsgType;
using quiz::Role;

void ConsoleManager::onPacket(const uint8_t mac[6], const quiz::Header& hdr, const uint8_t* data) {
  Console* c = nullptr;
  if (hdr.senderRole == Role::Player && hdr.senderId >= 1 && hdr.senderId <= QuizConfig::MAX_PLAYERS) {
    c = &m_players[hdr.senderId - 1];
  } else if (hdr.senderRole == Role::Master) {
    c = &m_master;
  }
  if (!c) return;

  if (!c->known || memcmp(c->mac, mac, 6) != 0) {
    char s[18];
    EspNowLink::macToString(mac, s);
    Serial.printf("[consoles] %s %u registered at %s\n", hdr.senderRole == Role::Master ? "master" : "player",
                  hdr.senderId, s);
    memcpy(c->mac, mac, 6);
    c->known = true;
  }
  c->lastSeenMs = millis();

  if (hdr.type == MsgType::Ping) {
    quiz::PingMsg m;
    memcpy(&m, data, sizeof m);
    if (m.uptimeS < c->uptimeS) Serial.printf("[consoles] id %u rebooted\n", hdr.senderId);
    c->batteryPercent = m.batteryPercent;
    c->batteryMv      = m.batteryMv;
    c->flags          = m.flags;
    c->uptimeS        = m.uptimeS;
    c->lastPingMs     = millis();
    if (m.flags & quiz::PING_FLAG_LOW_BATT)
      Serial.printf("[consoles] id %u LOW BATTERY (%u mV)\n", hdr.senderId, m.batteryMv);
  }
}

bool ConsoleManager::isOnline(const Console& c) const {
  return c.known && millis() - c.lastSeenMs < QuizConfig::CONSOLE_TIMEOUT_MS;
}

bool ConsoleManager::isPlayerOnline(uint8_t playerId) const {
  if (playerId < 1 || playerId > QuizConfig::MAX_PLAYERS) return false;
  return isOnline(m_players[playerId - 1]);
}

bool ConsoleManager::isMasterOnline() const { return isOnline(m_master); }
