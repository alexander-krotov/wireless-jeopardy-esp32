// Quiz master console firmware: START and RESET buttons + status LED.
#include <Arduino.h>

#include "Battery.h"
#include "Button.h"
#include "EspNowLink.h"
#include "Pinger.h"
#include "RgbLed.h"
#include "QuizConfig.h"
#include "QuizProtocol.h"
#include "pins.h"

using namespace quiz;

static EspNowLink g_link;
static Button     g_btnStart(PIN_BTN_START, true, QuizConfig::BUTTON_DEBOUNCE_MS);
static Button     g_btnReset(PIN_BTN_RESET, true, QuizConfig::BUTTON_DEBOUNCE_MS);
static RgbLed     g_led(PIN_STATUS_LED);
static Battery    g_battery(PIN_BATTERY_ADC, BATTERY_DIVIDER);
static Pinger     g_pinger(g_link, g_battery, Role::Master, 0);

static GameState g_state       = GameState::Idle;
static uint8_t   g_winner      = 0;
static uint32_t  g_lastStateMs = 0;
static bool      g_haveState   = false;

static void sendCommand(MasterCommand cmd) {
  MasterCmdMsg m{};
  fillHeader(m.hdr, MsgType::MasterCmd, Role::Master, 0);
  m.cmd = cmd;
  g_link.sendBroadcast(&m, sizeof m);  // TODO: unicast to the base MAC once learned
  Serial.println(cmd == MasterCommand::Start ? "-> START" : "-> RESET");
}

static void handlePacket(const EspNowPacket& p) {
  const Header* h = validate(p.data, p.len);
  if (!h || h->senderRole != Role::Base || h->type != MsgType::State) return;
  StateMsg m;
  memcpy(&m, p.data, sizeof m);
  if (m.state != g_state || m.winnerId != g_winner) {
    Serial.printf("base: %s winner=%u\n", toString(m.state), m.winnerId);
  }
  g_state       = m.state;
  g_winner      = m.winnerId;
  g_lastStateMs = millis();
  g_haveState   = true;
}

// Status LED (WS2812):
//   dim white = idle, green blinking = timer running, yellow = a player buzzed,
//   red slow blink = time out, blue double flash = no link to base.
static void updateLed() {
  using P = RgbLed::Pattern;
  if (!g_haveState || millis() - g_lastStateMs > QuizConfig::BASE_LINK_TIMEOUT_MS) {
    g_led.set(RgbLed::BLUE, P::DoubleFlash);
  } else {
    switch (g_state) {
      case GameState::Idle:      g_led.set(0x202020); break;
      case GameState::Running:   g_led.set(RgbLed::GREEN, P::BlinkFast); break;
      case GameState::Answering: g_led.set(RgbLed::YELLOW); break;
      case GameState::Timeout:   g_led.set(RgbLed::RED, P::BlinkSlow); break;
    }
  }
  g_led.update();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Quiz master console ===");

  g_btnStart.begin();
  g_btnReset.begin();
  g_led.begin();
  g_battery.begin();
  if (!g_link.begin(QuizConfig::WIFI_CHANNEL)) Serial.println("ESP-NOW init FAILED");
  EspNowLink::printOwnMac();
  g_pinger.begin();
}

void loop() {
  EspNowPacket p;
  while (g_link.receive(p)) handlePacket(p);

  g_btnStart.update();
  g_btnReset.update();
  if (g_btnStart.pressed()) sendCommand(MasterCommand::Start);
  if (g_btnReset.pressed()) sendCommand(MasterCommand::Reset);

  g_pinger.update();

  updateLed();
}
