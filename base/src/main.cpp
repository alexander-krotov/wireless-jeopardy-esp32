// Base module firmware: game logic, main display, ESP-NOW hub.
#include <Arduino.h>
#include <Preferences.h>

#include "EspNowLink.h"
#include "QuizConfig.h"
#include "QuizProtocol.h"
#include "audio/Speaker.h"
#include "comm/ConsoleManager.h"
#include "game/GameStateMachine.h"
#include "ui/Display.h"

using namespace quiz;

static EspNowLink       g_link;
static ConsoleManager   g_consoles;
static GameStateMachine g_game;
static Display          g_display;
static Speaker          g_speaker;
static uint32_t         g_lastBroadcastMs = 0;
static Preferences      g_prefs;

static constexpr uint32_t MIN_ANSWER_TIME_MS = 3000;
static constexpr uint32_t MAX_ANSWER_TIME_MS = 60000;

// Countdown beeps: a short beep as each of the last 2 seconds appears on screen,
// then a longer, lower one when the time runs out (3 beeps in total).
static constexpr uint32_t COUNTDOWN_BEEP_SECONDS = 2;
static constexpr uint16_t TICK_BEEP_HZ           = 1500;
static constexpr uint16_t TICK_BEEP_MS           = 100;
static constexpr uint16_t TIMEOUT_BEEP_HZ        = 1000;
static constexpr uint16_t TIMEOUT_BEEP_MS        = 400;
// Short beep when a player number appears on screen.
static constexpr uint16_t ANSWER_BEEP_HZ         = 2000;
static constexpr uint16_t ANSWER_BEEP_MS         = 80;

// Touch -/+ on the answer-time setting; persisted in NVS.
static void onAnswerTimeChange(int32_t deltaMs) {
  if (g_game.state() == GameState::Running) return;
  int32_t t = (int32_t)g_game.answerTimeMs() + deltaMs;
  t         = constrain(t, (int32_t)MIN_ANSWER_TIME_MS, (int32_t)MAX_ANSWER_TIME_MS);
  g_game.setAnswerTimeMs((uint32_t)t);
  g_prefs.putUInt("answerMs", (uint32_t)t);
  Serial.printf("[settings] answer time %ld ms\n", (long)t);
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
    if (lastState != GameState::Running) lastBeepSec = 0;
    uint32_t sec = (g_game.remainingMs() + 999) / 1000;  // the number on screen
    if (sec >= 1 && sec <= COUNTDOWN_BEEP_SECONDS && sec != lastBeepSec) {
      g_speaker.beep(TICK_BEEP_HZ, TICK_BEEP_MS);
      lastBeepSec = sec;
    }
  } else if (s == GameState::Timeout && lastState == GameState::Running) {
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

  g_prefs.begin("quiz", false);
  uint32_t answerMs = g_prefs.getUInt("answerMs", QuizConfig::DEFAULT_ANSWER_TIME_MS);
  g_game.begin(constrain(answerMs, MIN_ANSWER_TIME_MS, MAX_ANSWER_TIME_MS));

  if (!g_display.begin(onAnswerTimeChange)) Serial.println("Display init FAILED");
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

  g_display.render(g_game, g_consoles);
  g_display.update();
}
