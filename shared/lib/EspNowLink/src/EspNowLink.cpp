#include "EspNowLink.h"

#include <WiFi.h>
#include <esp_idf_version.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <soc/soc_caps.h>

const uint8_t EspNowLink::BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Frames are copied out of the WiFi-task callback into this queue and
// drained from loop() via receive().
static QueueHandle_t s_rxQueue = nullptr;

static void pushPacket(const uint8_t* mac, const uint8_t* data, int len) {
  if (!s_rxQueue || len <= 0 || len > (int)sizeof(EspNowPacket::data)) return;
  EspNowPacket p;
  p.rxUs = micros();
  memcpy(p.mac, mac, 6);
  p.len = (uint8_t)len;
  memcpy(p.data, data, len);
  xQueueSend(s_rxQueue, &p, 0);  // drop if full
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void onRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  pushPacket(info->src_addr, data, len);
}
#else
static void onRecv(const uint8_t* mac, const uint8_t* data, int len) { pushPacket(mac, data, len); }
#endif

bool EspNowLink::begin(uint8_t channel) {
  m_channel = channel;
  if (!s_rxQueue) s_rxQueue = xQueueCreate(16, sizeof(EspNowPacket));

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
#if defined(SOC_WIFI_SUPPORT_5G) && SOC_WIFI_SUPPORT_5G && ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 4, 0)
  // Dual-band chips (ESP32-C5): stay on 2.4 GHz so the 2.4 GHz-only consoles hear us.
  esp_wifi_set_band_mode(WIFI_BAND_MODE_2G_ONLY);
#endif
  esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) return false;
  esp_now_register_recv_cb(onRecv);
  return ensurePeer(BROADCAST_MAC);
}

bool EspNowLink::ensurePeer(const uint8_t mac[6]) {
  if (esp_now_is_peer_exist(mac)) return true;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = m_channel;
  peer.ifidx   = WIFI_IF_STA;
  peer.encrypt = false;
  return esp_now_add_peer(&peer) == ESP_OK;
}

bool EspNowLink::sendBroadcast(const void* data, size_t len) { return sendTo(BROADCAST_MAC, data, len); }

bool EspNowLink::sendTo(const uint8_t mac[6], const void* data, size_t len) {
  if (!ensurePeer(mac)) return false;
  if (esp_now_send(mac, static_cast<const uint8_t*>(data), len) != ESP_OK) return false;
  m_txCount++;
  return true;
}

bool EspNowLink::receive(EspNowPacket& out) {
  return s_rxQueue && xQueueReceive(s_rxQueue, &out, 0) == pdTRUE;
}

void EspNowLink::macToString(const uint8_t mac[6], char out[18]) {
  snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void EspNowLink::printOwnMac() {
  Serial.print("MAC: ");
  Serial.println(WiFi.macAddress());
}
