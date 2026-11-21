// Base module firmware: game logic, main display, ESP-NOW hub.
#include <Arduino.h>
#include <Preferences.h>

#include "EspNowLink.h"
#include "QuizConfig.h"
#include "QuizProtocol.h"
#include "comm/ConsoleManager.h"
#include "game/GameStateMachine.h"
#include "ui/Display.h"

using namespace quiz;

static EspNowLink       g_link;
static ConsoleManager   g_consoles;
static GameStateMachine g_game;
static Display          g_display;
static uint32_t         g_lastBroadcastMs = 0;
static Preferences      g_prefs;

static constexpr uint32_t MIN_ANSWER_TIME_MS = 3000;
static constexpr uint32_t MAX_ANSWER_TIME_MS = 60000;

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

static void handlePacket(const EspNowPacket& p) {
  const Header* h = validate(p.data, p.len);
  if (!h) return;
  g_consoles.onPacket(p.mac, *h, p.data);

  switch (h->type) {
    case MsgType::Buzz: {
      if (h->senderRole != Role::Player) break;
      BuzzMsg m;
      memcpy(&m, p.data, sizeof m);
      g_game.buzz(m.hdr.senderId, m.roundId, m.reactionUs);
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
  if (!g_link.begin(QuizConfig::WIFI_CHANNEL)) Serial.println("ESP-NOW init FAILED");
  EspNowLink::printOwnMac();
}

void loop() {
  EspNowPacket p;
  while (g_link.receive(p)) handlePacket(p);

  g_game.update();

  if (g_game.consumeChanged() || millis() - g_lastBroadcastMs >= QuizConfig::STATE_BROADCAST_INTERVAL_MS)
    broadcastState();

  g_display.render(g_game, g_consoles);
  g_display.update();
}
