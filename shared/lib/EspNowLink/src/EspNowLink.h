#pragma once
#include <Arduino.h>

// One received ESP-NOW frame, copied out of the WiFi callback.
struct EspNowPacket {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[64];  // our messages are small; ESP-NOW max is 250
};

// Minimal ESP-NOW transport. The receive callback runs in the WiFi task, so
// frames are queued there and consumed from loop() via receive().
class EspNowLink {
 public:
  static const uint8_t BROADCAST_MAC[6];

  bool begin(uint8_t channel);
  bool sendBroadcast(const void* data, size_t len);
  bool sendTo(const uint8_t mac[6], const void* data, size_t len);

  // Non-blocking. Returns true and fills `out` if a frame was waiting.
  bool receive(EspNowPacket& out);

  static void macToString(const uint8_t mac[6], char out[18]);
  static void printOwnMac();

 private:
  bool ensurePeer(const uint8_t mac[6]);
  uint8_t m_channel = 1;
};
