// Quiz master console firmware: START and RESET buttons + status LED.
//
// Power: the master only needs to hear the base to learn its MAC (the LED
// does not show the game state). Once the base is known the receiver is in
// modem sleep; commands and pings go unicast, and their link-level ACKs show
// that the base is still there (see BaseLink). If one is not acknowledged the
// receiver is switched fully on until the base is heard again.
#include <Arduino.h>

#include "BaseLink.h"
#include "Battery.h"
#include "Button.h"
#include "EspNowLink.h"
#include "Pinger.h"
#include "RgbLed.h"
#include "QuizConfig.h"
#include "QuizProtocol.h"
#include "pins.h"

using namespace quiz;

static constexpr uint32_t CPU_MHZ = 80;  // lowest clock WiFi works with

static EspNowLink g_link;
static Button     g_btnStart(PIN_BTN_START, true, QuizConfig::BUTTON_DEBOUNCE_MS);
static Button     g_btnReset(PIN_BTN_RESET, true, QuizConfig::BUTTON_DEBOUNCE_MS);
static RgbLed     g_led(PIN_STATUS_LED);
static Battery    g_battery(PIN_BATTERY_ADC, BATTERY_DIVIDER);
static Pinger     g_pinger(g_link, g_battery, Role::Master, 0);
static BaseLink   g_base(g_link);

static GameState g_state  = GameState::Idle;
static uint8_t   g_winner = 0;

static void sendCommand(MasterCommand cmd) {
  MasterCmdMsg m{};
  fillHeader(m.hdr, MsgType::MasterCmd, Role::Master, 0);
  m.cmd = cmd;
  // Unicast gets ESP-NOW's link-level ACK + retransmissions; broadcast until the base is known.
  if (g_base.linked()) g_link.sendTo(g_base.mac(), &m, sizeof m);
  else g_link.sendBroadcast(&m, sizeof m);
  Serial.println(cmd == MasterCommand::Start ? "-> START" : "-> RESET");
}

static void handlePacket(const EspNowPacket& p) {
  const Header* h = validate(p.data, p.len);
  if (!h || h->senderRole != Role::Base) return;
  g_base.onBasePacket(p.mac);
  if (h->type != MsgType::State) return;
  StateMsg m;
  memcpy(&m, p.data, sizeof m);
  if (m.state != g_state || m.winnerId != g_winner) {
    Serial.printf("base: %s winner=%u\n", toString(m.state), m.winnerId);
  }
  g_state  = m.state;
  g_winner = m.winnerId;
}

// TEST: blocks, blinking green for durationMs, then turns the LED off.
static void testBlinkGreen(uint32_t durationMs) {
  uint32_t start = millis();
  while (millis() - start < durationMs) {
    bool on = ((millis() - start) / 250) % 2 == 0;  // 2 Hz: 250 ms on, 250 ms off
    g_led.set(on ? RgbLed::GREEN : RgbLed::OFF);
    g_led.update();
    delay(10);
  }
  g_led.off();
  g_led.update();
}

void setup() {
  setCpuFrequencyMhz(CPU_MHZ);
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Quiz master console ===");

  g_btnStart.begin();
  g_btnReset.begin();
  g_led.begin();
  g_battery.begin();
  if (!g_link.begin(QuizConfig::WIFI_CHANNEL)) Serial.println("ESP-NOW init FAILED");
  g_base.begin();
  EspNowLink::printOwnMac();

  // TEST: blink green for 3 s to show setup reached this point.
  Serial.println("TEST: blinking green");
  testBlinkGreen(3000);

  g_pinger.begin();
}

void loop() {
  EspNowPacket p;
  while (g_link.receive(p)) handlePacket(p);
  EspNowSendResult r;
  while (g_link.sendResult(r)) g_base.onSendResult(r);

  g_btnStart.update();
  g_btnReset.update();
  if (g_btnStart.pressed()) sendCommand(MasterCommand::Start);
  if (g_btnReset.pressed()) sendCommand(MasterCommand::Reset);

  // Unicast pings once the base is known: their ACKs keep the link alive while the receiver sleeps.
  g_pinger.setTarget(g_base.mac());
  g_pinger.update();

  g_base.updateRadio(false);  // nothing beyond finding the base needs the receiver

  // Yield for 1 ms so the idle task runs and the CPU waits for interrupts
  // instead of spinning.
  delay(1);
}
