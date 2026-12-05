// Player console firmware: one buzzer button + signal LEDs.
//
// The console does not interpret the game: every button press is sent to the
// base straight away, whatever the game state, and resent until the base
// acknowledges it. The base alone decides whether the press wins, is a false
// start or is ignored. Game state from the base is used only for the LED.
#include <Arduino.h>

#include "Battery.h"
#include "Button.h"
#include "EspNowLink.h"
#include "Leds.h"
#include "Pinger.h"
#include "QuizConfig.h"
#include "QuizProtocol.h"
#include "pins.h"

#ifndef PLAYER_ID
#error "PLAYER_ID must be defined (see platformio.ini)"
#endif

using namespace quiz;

// Resend an unacknowledged press this often, at most PRESS_MAX_SENDS times in total.
static constexpr uint32_t PRESS_RESEND_MS = 15;
static constexpr uint8_t  PRESS_MAX_SENDS = 8;

static EspNowLink g_link;
static Button     g_button(PIN_BUZZER_BUTTON, true, QuizConfig::BUTTON_DEBOUNCE_MS);
static Leds       g_leds(PIN_STATUS_LED);
static Battery    g_battery(PIN_BATTERY_ADC, BATTERY_DIVIDER);
static Pinger     g_pinger(g_link, g_battery, Role::Player, PLAYER_ID);

// Base address and last known state (LED only).
static uint8_t   g_baseMac[6]  = {};
static bool      g_haveBase    = false;
static GameState g_state       = GameState::Idle;
static uint8_t   g_winner      = 0;
static uint32_t  g_lastBaseMs  = 0;

// The press waiting for an ack.
static uint16_t g_pressId     = 0;
static uint32_t g_pressedAtUs = 0;
static uint8_t  g_sendsLeft   = 0;
static uint32_t g_lastSendMs  = 0;

static bool baseLinked() { return g_haveBase && millis() - g_lastBaseMs <= QuizConfig::BASE_LINK_TIMEOUT_MS; }

static void sendPress() {
  PressMsg m{};
  fillHeader(m.hdr, MsgType::Press, Role::Player, PLAYER_ID);
  m.pressId = g_pressId;
  m.ageUs   = micros() - g_pressedAtUs;
  // Unicast gets ESP-NOW's link-level ACK + retransmissions; broadcast until the base is known.
  if (baseLinked()) g_link.sendTo(g_baseMac, &m, sizeof m);
  else g_link.sendBroadcast(&m, sizeof m);
  g_lastSendMs = millis();
  g_sendsLeft--;
}

static void handlePacket(const EspNowPacket& p) {
  const Header* h = validate(p.data, p.len);
  if (!h || h->senderRole != Role::Base) return;

  memcpy(g_baseMac, p.mac, 6);
  g_haveBase   = true;
  g_lastBaseMs = millis();

  if (h->type == MsgType::State) {
    StateMsg m;
    memcpy(&m, p.data, sizeof m);
    g_state  = m.state;
    g_winner = m.winnerId;
  } else if (h->type == MsgType::PressAck) {
    PressAckMsg m;
    memcpy(&m, p.data, sizeof m);
    if (m.playerId == PLAYER_ID && m.pressId == g_pressId) g_sendsLeft = 0;
  }
}

static void updateLeds() {
  if (!baseLinked()) {
    g_leds.setMode(Leds::Mode::NoLink);
  } else if (g_sendsLeft > 0) {
    g_leds.setMode(Leds::Mode::Buzzed);  // press not acknowledged yet
  } else {
    // The timer state is not shown: the LED stays off while it runs.
    switch (g_state) {
      case GameState::Answering:
        g_leds.setMode(g_winner == PLAYER_ID ? Leds::Mode::Winner : Leds::Mode::Off);
        break;
      default:
        g_leds.setMode(Leds::Mode::Off);
        break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n=== Quiz player %d ===\n", PLAYER_ID);

  // Random start, so the base never mistakes the first press after a reboot
  // for a resent copy of an earlier one.
  g_pressId = (uint16_t)esp_random();

  g_button.begin();
  g_leds.begin();
  g_battery.begin();
  if (!g_link.begin(QuizConfig::WIFI_CHANNEL)) Serial.println("ESP-NOW init FAILED");
  EspNowLink::printOwnMac();

  // TEST: blink green for 3 s to show setup reached this point.
  Serial.println("TEST: blinking green");
  g_leds.testBlinkGreen(3000);

  g_pinger.begin();
}

void loop() {
  // Button first: a press goes out before anything else is processed.
  g_button.update();
  if (g_button.pressed()) {
    g_pressId++;
    g_pressedAtUs = g_button.pressedAtUs();
    g_sendsLeft   = PRESS_MAX_SENDS;
    sendPress();
    Serial.printf("PRESS %u\n", g_pressId);
  }

  EspNowPacket p;
  while (g_link.receive(p)) handlePacket(p);

  if (g_sendsLeft > 0 && millis() - g_lastSendMs >= PRESS_RESEND_MS) sendPress();

  g_pinger.update();

  updateLeds();
  g_leds.update();
}
