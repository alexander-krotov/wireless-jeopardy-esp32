#pragma once
#include <Arduino.h>
#include <WiFiUdp.h>

// WiZ smart lamp on the base's WiFi access point, controlled with the lamp's
// local UDP JSON protocol (port 38899; "Allow local communication" must be on
// in the WiZ app, which is the default).
//
// Logs devices joining / leaving the access point, and looks for WiZ lamps by
// broadcasting getSystemConfig every few seconds. A lamp that stops answering
// for LOST_AFTER_MS is logged as lost; found() goes false until it answers again.
//
// Colour commands are fire-and-forget UDP; each is sent once more after
// REPEAT_AFTER_MS in case a packet was lost (setPilot sets the full state,
// so a repeat is harmless).
class WizLamp {
 public:
  static constexpr uint16_t LAMP_PORT        = 38899;
  static constexpr uint32_t SEARCH_PERIOD_MS = 5000;
  static constexpr uint32_t LOST_AFTER_MS    = 3 * SEARCH_PERIOD_MS + 1000;
  static constexpr uint32_t REPEAT_AFTER_MS  = 150;

  // Call after the access point is up.
  void begin();
  // Call every loop: sends the periodic search, reads lamp replies.
  void update();

  bool      found() const { return m_found; }
  IPAddress ip() const { return m_ip; }

  // Fire-and-forget colour commands to the found lamp (no-op if none).
  void setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t dimming = 100);
  void off();

 private:
  void sendSearch();
  void send(const IPAddress& to, const char* json);
  void command(const char* json);
  void handleReply(const IPAddress& from, const char* json);

  WiFiUDP   m_udp;
  bool      m_ok           = false;
  bool      m_found        = false;
  IPAddress m_ip;
  char      m_mac[13]      = "";
  uint32_t  m_lastSearchMs = 0;
  uint32_t  m_lastReplyMs  = 0;
  char      m_lastCmd[128] = "";  // last colour command, for the repeat
  bool      m_repeatDue    = false;
  uint32_t  m_cmdSentMs    = 0;
};
