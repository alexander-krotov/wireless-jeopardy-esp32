// Player console firmware: one buzzer button + signal LEDs.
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

static constexpr uint8_t  BUZZ_RETRIES       = 3;
static constexpr uint32_t BUZZ_RETRY_MS      = 20;

static EspNowLink g_link;
static Button     g_button(PIN_BUZZER_BUTTON, true, QuizConfig::BUTTON_DEBOUNCE_MS);
static Leds       g_leds(PIN_STATUS_LED);
static Battery    g_battery(PIN_BATTERY_ADC, BATTERY_DIVIDER);
static Pinger     g_pinger(g_link, g_battery, Role::Player, PLAYER_ID);

// Last known state from the base
static GameState g_state       = GameState::Idle;
static uint8_t   g_round       = 0;
static uint8_t   g_winner      = 0;
static uint32_t  g_lastStateMs = 0;
static bool      g_haveState   = false;

// Buzz bookkeeping for the current round
static uint32_t g_runningSinceUs = 0;
static bool     g_buzzed         = false;
static uint32_t g_reactionUs     = 0;
static uint8_t  g_retriesLeft    = 0;
static uint32_t g_lastBuzzMs     = 0;

static void sendBuzz() {
  BuzzMsg m{};
  fillHeader(m.hdr, MsgType::Buzz, Role::Player, PLAYER_ID);
  m.roundId    = g_round;
  m.reactionUs = g_reactionUs;
  g_link.sendBroadcast(&m, sizeof m);  // TODO: unicast to the base MAC once learned
  g_lastBuzzMs = millis();
}

static void onState(const StateMsg& m) {
  bool newRound = m.state == GameState::Running && (g_state != GameState::Running || m.roundId != g_round);
  if (newRound) {
    g_runningSinceUs = micros();
    g_buzzed         = false;
    g_retriesLeft    = 0;
  }
  g_state       = m.state;
  g_round       = m.roundId;
  g_winner      = m.winnerId;
  g_lastStateMs = millis();
  g_haveState   = true;
}

static void handlePacket(const EspNowPacket& p) {
  const Header* h = validate(p.data, p.len);
  if (!h || h->senderRole != Role::Base || h->type != MsgType::State) return;
  StateMsg m;
  memcpy(&m, p.data, sizeof m);
  onState(m);
}

static void updateLeds() {
  if (!g_haveState || millis() - g_lastStateMs > QuizConfig::BASE_LINK_TIMEOUT_MS) {
    g_leds.setMode(Leds::Mode::NoLink);
    return;
  }
  switch (g_state) {
    case GameState::Running:
      g_leds.setMode(g_buzzed ? Leds::Mode::Buzzed : Leds::Mode::Armed);
      break;
    case GameState::Answering:
      g_leds.setMode(g_winner == PLAYER_ID ? Leds::Mode::Winner : Leds::Mode::Lost);
      break;
    default:
      g_leds.setMode(Leds::Mode::Off);
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n=== Quiz player %d ===\n", PLAYER_ID);

  g_button.begin();
  g_leds.begin();
  g_battery.begin();
  if (!g_link.begin(QuizConfig::WIFI_CHANNEL)) Serial.println("ESP-NOW init FAILED");
  EspNowLink::printOwnMac();
  g_pinger.begin();
}

void loop() {
  EspNowPacket p;
  while (g_link.receive(p)) handlePacket(p);

  g_button.update();
  if (g_button.pressed() && g_state == GameState::Running && !g_buzzed) {
    g_buzzed      = true;
    g_reactionUs  = g_button.pressedAtUs() - g_runningSinceUs;
    g_retriesLeft = BUZZ_RETRIES;
    sendBuzz();
    Serial.printf("BUZZ (reaction %lu us)\n", (unsigned long)g_reactionUs);
  }

  // Resend until the base confirms by leaving the Running state.
  if (g_buzzed && g_state == GameState::Running && g_retriesLeft > 0 && millis() - g_lastBuzzMs >= BUZZ_RETRY_MS) {
    g_retriesLeft--;
    sendBuzz();
  }

  g_pinger.update();

  updateLeds();
  g_leds.update();
}
