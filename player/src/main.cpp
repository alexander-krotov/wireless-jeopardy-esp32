// Player console firmware: one buzzer button + signal LEDs.
//
// The console does not interpret the game: every button press is sent to the
// base straight away, whatever the game state, and resent until the base
// acknowledges it. The base alone decides whether the press wins, is a false
// start or is ignored. Game state from the base is used only for the LED.
//
// Power: the receiver is on full time only while the console needs to hear the
// base: until the base is found, for a few seconds after a press, while this
// player has the floor, and while the link is in doubt. Otherwise the radio is
// in modem sleep and link liveness comes from the link-level ACKs of the
// unicast pings (see BaseLink). Sending never waits for the radio, so presses
// are not delayed.
#include <Arduino.h>

#include "BaseLink.h"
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

// Keep the receiver fully on this long after a press (ack + who won).
static constexpr uint32_t LISTEN_AFTER_PRESS_MS = 3000;

static constexpr uint32_t CPU_MHZ = 80;  // lowest clock WiFi works with

static EspNowLink g_link;
static Button     g_button(PIN_BUZZER_BUTTON, true, QuizConfig::BUTTON_DEBOUNCE_MS);
static Leds       g_leds(PIN_STATUS_LED);
static Battery    g_battery(PIN_BATTERY_ADC, BATTERY_DIVIDER);
static Pinger     g_pinger(g_link, g_battery, Role::Player, PLAYER_ID);
static BaseLink   g_base(g_link);

// Last known game state (LED only).
static GameState g_state  = GameState::Idle;
static uint8_t   g_winner = 0;

static bool     g_pressedOnce = false;
static uint32_t g_lastPressMs = 0;

// The press waiting for an ack.
static uint16_t g_pressId     = 0;
static uint32_t g_pressedAtUs = 0;
static uint8_t  g_sendsLeft   = 0;
static uint32_t g_lastSendMs  = 0;

// Besides what BaseLink itself needs: hear the ack and the winner after a press.
static bool needListen() {
  if (g_sendsLeft > 0) return true;
  if (g_pressedOnce && millis() - g_lastPressMs < LISTEN_AFTER_PRESS_MS) return true;
  // Holding the floor: the red LED must go off when the base leaves ANSWERING.
  if (g_state == GameState::Answering && g_winner == PLAYER_ID) return true;
  return false;
}

static void sendPress() {
  PressMsg m{};
  fillHeader(m.hdr, MsgType::Press, Role::Player, PLAYER_ID);
  m.pressId = g_pressId;
  m.ageUs   = micros() - g_pressedAtUs;
  // Unicast gets ESP-NOW's link-level ACK + retransmissions; broadcast until the base is known.
  if (g_base.linked()) g_link.sendTo(g_base.mac(), &m, sizeof m);
  else g_link.sendBroadcast(&m, sizeof m);
  g_lastSendMs = millis();
  g_sendsLeft--;
}

static void handlePacket(const EspNowPacket& p) {
  const Header* h = validate(p.data, p.len);
  if (!h || h->senderRole != Role::Base) return;

  g_base.onBasePacket(p.mac);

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
  if (!g_base.linked()) {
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
  setCpuFrequencyMhz(CPU_MHZ);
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
  g_base.begin();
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
    g_pressedOnce = true;
    g_lastPressMs = millis();
    sendPress();
    Serial.printf("PRESS %u\n", g_pressId);
  }

  EspNowPacket p;
  while (g_link.receive(p)) handlePacket(p);
  EspNowSendResult r;
  while (g_link.sendResult(r)) g_base.onSendResult(r);

  if (g_sendsLeft > 0 && millis() - g_lastSendMs >= PRESS_RESEND_MS) sendPress();

  // Unicast pings once the base is known: their ACKs keep the link alive while the receiver sleeps.
  g_pinger.setTarget(g_base.mac());
  g_pinger.update();

  g_base.updateRadio(needListen());
  updateLeds();
  g_leds.update();

  // Yield for 1 ms so the idle task runs and the CPU waits for interrupts
  // instead of spinning. Adds at most 1 ms to the press detection.
  delay(1);
}
