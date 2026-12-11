#include "BaseLink.h"

#include "QuizConfig.h"

// With the receiver asleep the base is heard only through ping ACKs: allow
// two missed pings before calling the link lost.
static constexpr uint32_t SLEEP_LINK_TIMEOUT_MS = 2 * QuizConfig::PING_INTERVAL_MAX_MS + 5000;

void BaseLink::begin() { m_listenSinceMs = millis(); }

void BaseLink::noteAlive() {
  m_lastSeenMs     = millis();
  m_deliveryFailed = false;
}

void BaseLink::onBasePacket(const uint8_t mac[6]) {
  memcpy(m_mac, mac, 6);
  m_known = true;
  noteAlive();
}

void BaseLink::onSendResult(const EspNowSendResult& r) {
  if (!m_known || memcmp(r.mac, m_mac, 6) != 0) return;
  if (r.ok) {
    noteAlive();
  } else if (!m_deliveryFailed) {
    m_deliveryFailed = true;  // listen until the base is heard again
    Serial.println("base did not ACK");
  }
}

bool BaseLink::linked() const {
  if (!m_known) return false;
  uint32_t now = millis();
  if (now - m_lastSeenMs > SLEEP_LINK_TIMEOUT_MS) return false;
  // Receiver fully on: the base's STATE broadcasts (every 250 ms) must be heard.
  if (m_link.listenAlways()) {
    uint32_t heardMs = min(now - m_lastSeenMs, now - m_listenSinceMs);
    if (heardMs > QuizConfig::BASE_LINK_TIMEOUT_MS) return false;
  }
  return true;
}

void BaseLink::updateRadio(bool needListen) {
  bool want = needListen || !m_known || m_deliveryFailed || !linked();
  if (want == m_link.listenAlways()) return;
  if (!m_link.setListenAlways(want)) {
    Serial.println("radio power change FAILED");
    return;
  }
  if (want) m_listenSinceMs = millis();
  Serial.printf("radio: %s\n", want ? "listening" : "power save");
}
