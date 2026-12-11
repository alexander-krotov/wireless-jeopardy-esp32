#pragma once
#include <Arduino.h>

#include "EspNowLink.h"

// A console's view of the base: its MAC, whether it is reachable, and the
// receiver power that follows from that.
//
// The receiver is fully on while the base is unknown or the link is in doubt
// (a unicast to the base went unacknowledged, or nothing heard for too long),
// and whenever the console asks for it. Otherwise it is in modem sleep, and
// the link-level ACKs of unicast frames to the base (the pings) are the proof
// that the base is still there.
class BaseLink {
 public:
  explicit BaseLink(EspNowLink& link) : m_link(link) {}

  void begin();  // call right after EspNowLink::begin(): the receiver starts fully on

  void onBasePacket(const uint8_t mac[6]);         // any valid packet from the base
  void onSendResult(const EspNowSendResult& r);    // from EspNowLink::sendResult()

  bool           known() const { return m_known; }
  const uint8_t* mac() const { return m_known ? m_mac : nullptr; }  // nullptr = unknown
  bool           linked() const;

  // Call every loop. needListen = the console itself wants to hear the base now.
  void updateRadio(bool needListen);

 private:
  void noteAlive();

  EspNowLink& m_link;
  uint8_t     m_mac[6]         = {};
  bool        m_known          = false;
  uint32_t    m_lastSeenMs     = 0;  // last packet from the base or ACK by it
  uint32_t    m_listenSinceMs  = 0;  // when the receiver was last switched fully on
  bool        m_deliveryFailed = false;
};
