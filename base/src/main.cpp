// Base module firmware: game logic, main display, ESP-NOW hub.
#include <Arduino.h>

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

  g_display.begin();
  if (!g_link.begin(QuizConfig::WIFI_CHANNEL)) Serial.println("ESP-NOW init FAILED");
  EspNowLink::printOwnMac();
  g_game.begin(QuizConfig::DEFAULT_ANSWER_TIME_MS);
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
