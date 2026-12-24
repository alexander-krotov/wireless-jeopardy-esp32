#pragma once
#include <Arduino.h>

// One received ESP-NOW frame, copied out of the WiFi callback.
struct EspNowPacket {
  uint8_t mac[6];
  uint8_t len;
  uint32_t rxUs;     // micros() when the frame arrived (before queueing)
  uint8_t data[64];  // our messages are small; ESP-NOW max is 250
};

// Outcome of one unicast frame: ok = the peer's radio acknowledged it
// (after ESP-NOW's own retransmissions). Broadcasts have no outcome.
struct EspNowSendResult {
  uint8_t mac[6];
  bool    ok;
};

// Minimal ESP-NOW transport. The receive callback runs in the WiFi task, so
// frames are queued there and consumed from loop() via receive().
class EspNowLink {
 public:
  static const uint8_t BROADCAST_MAC[6];

  bool begin(uint8_t channel);
  // Also run a WiFi access point (call after begin). It shares the ESP-NOW
  // channel; ESP-NOW keeps using the station interface and its MAC.
  bool startAccessPoint(const char* ssid, const char* password);
  bool sendBroadcast(const void* data, size_t len);
  bool sendTo(const uint8_t mac[6], const void* data, size_t len);

  // Non-blocking. Returns true and fills `out` if a frame was waiting.
  bool receive(EspNowPacket& out);

  // Non-blocking. Returns true and fills `out` if a unicast delivery outcome was waiting.
  bool sendResult(EspNowSendResult& out);

  // Receiver power. true (default after begin): the receiver is always on.
  // false: modem sleep, the receiver wakes only for a short window each
  // second. Sending works immediately in both modes.
  bool setListenAlways(bool on);
  bool listenAlways() const { return m_listenAlways; }

  // Number of frames handed to the radio so far (e.g. to flash an activity LED).
  uint32_t txCount() const { return m_txCount; }

  static void macToString(const uint8_t mac[6], char out[18]);
  static void printOwnMac();

 private:
  bool ensurePeer(const uint8_t mac[6]);
  uint8_t  m_channel = 1;
  uint32_t m_txCount = 0;
  bool     m_listenAlways = true;
};
