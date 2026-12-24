#include "WizLamp.h"

#include <WiFi.h>

namespace {
// Local port the replies come back to (any free port works: lamps answer the sender).
constexpr uint16_t LOCAL_PORT = 38898;

void logStationEvent(arduino_event_id_t event, arduino_event_info_t info) {
  const uint8_t* mac = nullptr;
  switch (event) {
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
      mac = info.wifi_ap_staconnected.mac;
      Serial.printf("[wifi] device joined: %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0], mac[1], mac[2], mac[3],
                    mac[4], mac[5]);
      break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
      mac = info.wifi_ap_stadisconnected.mac;
      Serial.printf("[wifi] device left: %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0], mac[1], mac[2], mac[3],
                    mac[4], mac[5]);
      break;
    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
      mac = info.wifi_ap_staipassigned.mac;
      Serial.printf("[wifi] device %02X:%02X:%02X:%02X:%02X:%02X got IP %s\n", mac[0], mac[1], mac[2], mac[3],
                    mac[4], mac[5], IPAddress(info.wifi_ap_staipassigned.ip.addr).toString().c_str());
      break;
    default:
      break;
  }
}

// Copies the string value of "key" from a flat-enough JSON reply; "" if absent.
void jsonString(const char* json, const char* key, char* out, size_t outLen) {
  out[0] = '\0';
  char pattern[32];
  snprintf(pattern, sizeof pattern, "\"%s\":\"", key);
  const char* p = strstr(json, pattern);
  if (!p) return;
  p += strlen(pattern);
  size_t n = 0;
  while (p[n] && p[n] != '"' && n + 1 < outLen) n++;
  memcpy(out, p, n);
  out[n] = '\0';
}
}  // namespace

void WizLamp::begin() {
  WiFi.onEvent(logStationEvent, ARDUINO_EVENT_WIFI_AP_STACONNECTED);
  WiFi.onEvent(logStationEvent, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);
  WiFi.onEvent(logStationEvent, ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED);
  m_ok = m_udp.begin(LOCAL_PORT);
  if (!m_ok) Serial.println("[lamp] UDP socket FAILED");
}

void WizLamp::update() {
  if (!m_ok) return;
  if (millis() - m_lastSearchMs >= SEARCH_PERIOD_MS) {
    m_lastSearchMs = millis();
    sendSearch();
  }
  if (m_found && millis() - m_lastReplyMs >= LOST_AFTER_MS) {
    Serial.printf("[lamp] lost: lamp at %s stopped answering\n", m_ip.toString().c_str());
    m_found     = false;
    m_repeatDue = false;
  }
  if (m_repeatDue && millis() - m_cmdSentMs >= REPEAT_AFTER_MS) {
    m_repeatDue = false;
    send(m_ip, m_lastCmd);
  }
  int len;
  while ((len = m_udp.parsePacket()) > 0) {
    char buf[512];
    int  n = m_udp.read(buf, sizeof buf - 1);
    if (n <= 0) continue;
    buf[n] = '\0';
    handleReply(m_udp.remoteIP(), buf);
  }
}

void WizLamp::sendSearch() {
  // Nobody on the access point: nothing to find.
  if (WiFi.softAPgetStationNum() == 0) return;
  send(WiFi.softAPBroadcastIP(), "{\"method\":\"getSystemConfig\",\"params\":{}}");
}

void WizLamp::send(const IPAddress& to, const char* json) {
  m_udp.beginPacket(to, LAMP_PORT);
  m_udp.write(reinterpret_cast<const uint8_t*>(json), strlen(json));
  m_udp.endPacket();
}

void WizLamp::command(const char* json) {
  if (!m_found) return;
  strlcpy(m_lastCmd, json, sizeof m_lastCmd);
  send(m_ip, m_lastCmd);
  m_cmdSentMs = millis();
  m_repeatDue = true;
}

void WizLamp::setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t dimming) {
  char msg[128];
  snprintf(msg, sizeof msg,
           "{\"method\":\"setPilot\",\"params\":{\"state\":true,\"r\":%u,\"g\":%u,\"b\":%u,\"dimming\":%u}}", r,
           g, b, constrain(dimming, 10, 100));
  command(msg);
}

void WizLamp::off() { command("{\"method\":\"setPilot\",\"params\":{\"state\":false}}"); }

void WizLamp::handleReply(const IPAddress& from, const char* json) {
  if (m_found && from == m_ip) m_lastReplyMs = millis();
  if (!strstr(json, "\"getSystemConfig\"")) {
    if (!strstr(json, "\"success\":true")) Serial.printf("[lamp] %s: %s\n", from.toString().c_str(), json);
    return;
  }
  char mac[13];
  jsonString(json, "mac", mac, sizeof mac);
  if (m_found && from == m_ip && strcmp(mac, m_mac) == 0) return;  // known lamp, nothing new

  char module[32], fw[16];
  jsonString(json, "moduleName", module, sizeof module);
  jsonString(json, "fwVersion", fw, sizeof fw);
  Serial.printf("[lamp] found WiZ lamp at %s: mac %s, module %s, firmware %s\n", from.toString().c_str(), mac,
                module, fw);
  Serial.printf("[lamp] reply: %s\n", json);
  m_found       = true;
  m_ip          = from;
  m_lastReplyMs = millis();
  strlcpy(m_mac, mac, sizeof m_mac);
}
