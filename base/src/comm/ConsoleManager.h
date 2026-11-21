#pragma once
#include <Arduino.h>

#include "QuizConfig.h"
#include "QuizProtocol.h"

// Tracks which consoles (players + master) are alive and their MAC addresses.
class ConsoleManager {
 public:
  struct Console {
    uint8_t  mac[6]     = {0};
    uint32_t lastSeenMs = 0;
    bool     known      = false;
    uint8_t  batteryPercent = quiz::BATTERY_PERCENT_UNKNOWN;
    uint16_t batteryMv      = quiz::BATTERY_MV_UNKNOWN;
    uint8_t  flags          = 0;
    uint32_t uptimeS        = 0;
    uint32_t lastPingMs     = 0;
  };

  // Call for every valid packet received.
  void onPacket(const uint8_t mac[6], const quiz::Header& hdr, const uint8_t* data);

  bool isPlayerOnline(uint8_t playerId) const;
  bool isMasterOnline() const;

  const Console& player(uint8_t playerId) const { return m_players[playerId - 1]; }
  const Console& master() const { return m_master; }

 private:
  bool isOnline(const Console& c) const;

  Console m_players[QuizConfig::MAX_PLAYERS];
  Console m_master;
};
