// Base module firmware: game logic, main display, ESP-NOW hub.
#include <Arduino.h>

#include "EspNowLink.h"
#include "QuizConfig.h"
#include "QuizProtocol.h"
#include "audio/Speaker.h"
#include "comm/ConsoleManager.h"
#include "game/GameStateMachine.h"
#include "settings/Settings.h"
#include "ui/Display.h"

using namespace quiz;

static EspNowLink       g_link;
static ConsoleManager   g_consoles;
static GameStateMachine g_game;
static Display          g_display;
static Speaker          g_speaker;
static uint32_t         g_lastBroadcastMs = 0;
static Settings         g_settings;

// Short, high beep when the timer starts (if enabled in settings).
static constexpr uint16_t START_BEEP_HZ          = 2500;
static constexpr uint16_t START_BEEP_MS          = 120;
// Countdown beeps (count set in settings, N): a short beep as each of the last
// N-1 seconds appears on screen, then a longer, lower one when the time runs out.
static constexpr uint16_t TICK_BEEP_HZ           = 1500;
static constexpr uint16_t TICK_BEEP_MS           = 100;
static constexpr uint16_t TIMEOUT_BEEP_HZ        = 1000;
static constexpr uint16_t TIMEOUT_BEEP_MS        = 400;
// Short beep when a player number appears on screen.
static constexpr uint16_t ANSWER_BEEP_HZ         = 2000;
static constexpr uint16_t ANSWER_BEEP_MS         = 80;

// Settings screen actions; Settings persists them in NVS.
static void onAnswerTimeChange(int32_t deltaMs) {
  if (g_game.state() == GameState::Running) return;
  g_settings.setAnswerTimeMs((int32_t)g_settings.answerTimeMs() + deltaMs);
  g_game.setAnswerTimeMs(g_settings.answerTimeMs());
}

static void onStartBeepChange(bool on) { g_settings.setStartBeep(on); }

static void onCountdownBeepsChange(int32_t delta) {
  g_settings.setCountdownBeeps((int32_t)g_settings.countdownBeeps() + delta);
}

static void onHandicapChange(int32_t deltaMs) {
  g_settings.setHandicapMs((int32_t)g_settings.handicapMs() + deltaMs);
  g_game.setHandicapMs(g_settings.handicapMs());
}

static void broadcastState() {
  StateMsg m{};
  fillHeader(m.hdr, MsgType::State, Role::Base, 0);
  m.state       = g_game.state();
  m.roundId     = g_game.roundId();
  m.winnerId    = g_game.winner();
  m.remainingMs = g_game.remainingMs();
  g_link.sendBroadcast(&m, sizeof m);
  g_lastBroadcastMs = millis();
}

static void updateSounds() {
  static GameState lastState   = GameState::Idle;
  static uint32_t  lastBeepSec = 0;

  GameState s = g_game.state();
  if (s == GameState::Running) {
    if (lastState != GameState::Running) {
      lastBeepSec = 0;
      if (g_settings.startBeep()) g_speaker.beep(START_BEEP_HZ, START_BEEP_MS);
    }
    uint32_t sec = (g_game.remainingMs() + 999) / 1000;  // the number on screen
    if (sec >= 1 && sec < g_settings.countdownBeeps() && sec != lastBeepSec) {
      g_speaker.beep(TICK_BEEP_HZ, TICK_BEEP_MS);
      lastBeepSec = sec;
    }
  } else if (s == GameState::Timeout && lastState == GameState::Running && g_settings.countdownBeeps()) {
    g_speaker.beep(TIMEOUT_BEEP_HZ, TIMEOUT_BEEP_MS);
  } else if (s == GameState::Answering && lastState != GameState::Answering) {
    g_speaker.beep(ANSWER_BEEP_HZ, ANSWER_BEEP_MS);
  }
  lastState = s;
}

// Last pressId seen per player: resent copies of a press are acked again but
// evaluated only once.
static uint16_t g_lastPressId[QuizConfig::MAX_PLAYERS];
static bool     g_havePressId[QuizConfig::MAX_PLAYERS];

static void handlePress(const EspNowPacket& p, const PressMsg& m) {
  uint8_t id = m.hdr.senderId;
  if (id < 1 || id > QuizConfig::MAX_PLAYERS) return;

  // Ack first (unicast: ESP-NOW retries it at MAC level) so the console stops resending.
  PressAckMsg ack{};
  fillHeader(ack.hdr, MsgType::PressAck, Role::Base, 0);
  ack.playerId = id;
  ack.pressId  = m.pressId;
  g_link.sendTo(p.mac, &ack, sizeof ack);

  if (g_havePressId[id - 1] && g_lastPressId[id - 1] == m.pressId) return;  // duplicate copy
  g_havePressId[id - 1] = true;
  g_lastPressId[id - 1] = m.pressId;

  // When the button went down, on the base clock.
  g_game.press(id, p.rxUs - m.ageUs);
}

static void handlePacket(const EspNowPacket& p) {
  const Header* h = validate(p.data, p.len);
  if (!h) return;
  g_consoles.onPacket(p.mac, *h, p.data);

  switch (h->type) {
    case MsgType::Press: {
      if (h->senderRole != Role::Player) break;
      PressMsg m;
      memcpy(&m, p.data, sizeof m);
      handlePress(p, m);
      break;
    }
    case MsgType::MasterCmd: {
      if (h->senderRole != Role::Master) break;
      MasterCmdMsg m;
      memcpy(&m, p.data, sizeof m);
      if (m.cmd == MasterCommand::Start) g_game.start();
      else if (m.cmd == MasterCommand::Reset) g_game.reset();
      break;
    }
    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== Quiz base ===");

  g_settings.begin();
  g_game.begin(g_settings.answerTimeMs());
  g_game.setHandicapMs(g_settings.handicapMs());

  SettingsActions actions;
  actions.changeAnswerTime     = onAnswerTimeChange;
  actions.setStartBeep         = onStartBeepChange;
  actions.changeCountdownBeeps = onCountdownBeepsChange;
  actions.changeHandicap       = onHandicapChange;
  if (!g_display.begin(actions)) Serial.println("Display init FAILED");
  // After the display: it brings up the shared I2C bus and the amplifier power.
  if (!g_speaker.begin(Wire)) Serial.println("Speaker init FAILED");
  if (!g_link.begin(QuizConfig::WIFI_CHANNEL)) Serial.println("ESP-NOW init FAILED");
  EspNowLink::printOwnMac();
}

void loop() {
  EspNowPacket p;
  while (g_link.receive(p)) handlePacket(p);

  g_game.update();
  updateSounds();

  if (g_game.consumeChanged() || millis() - g_lastBroadcastMs >= QuizConfig::STATE_BROADCAST_INTERVAL_MS)
    broadcastState();

  g_display.render(g_game, g_consoles, g_settings);
  g_display.update();
}
