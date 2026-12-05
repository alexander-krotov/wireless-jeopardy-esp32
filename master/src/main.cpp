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

// Activity LED: off, with a short flash after every frame sent (commands and pings).
static constexpr uint32_t TX_FLASH_MS    = 50;
static constexpr uint32_t TX_FLASH_COLOR = RgbLed::WHITE;
static uint32_t           g_seenTxCount  = 0;
static uint32_t           g_flashSinceMs = 0;
static bool               g_flashing     = false;

static GameState g_state  = GameState::Idle;
static uint8_t   g_winner = 0;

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
  g_state  = m.state;
  g_winner = m.winnerId;
}

static void updateLed() {
  if (g_link.txCount() != g_seenTxCount) {
    g_seenTxCount  = g_link.txCount();
    g_flashSinceMs = millis();
    g_flashing     = true;
    g_led.set(TX_FLASH_COLOR);
  } else if (g_flashing && millis() - g_flashSinceMs >= TX_FLASH_MS) {
    g_flashing = false;
    g_led.off();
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
