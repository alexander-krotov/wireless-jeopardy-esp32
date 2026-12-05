#include "QuizProtocol.h"

namespace quiz {

static uint16_t s_seq = 0;

void fillHeader(Header& h, MsgType type, Role role, uint8_t senderId) {
  h.magic      = PROTOCOL_MAGIC;
  h.version    = PROTOCOL_VERSION;
  h.type       = type;
  h.senderRole = role;
  h.senderId   = senderId;
  h.seq        = ++s_seq;
}

size_t expectedSize(MsgType type) {
  switch (type) {
    case MsgType::Ping:      return sizeof(PingMsg);
    case MsgType::State:     return sizeof(StateMsg);
    case MsgType::Press:     return sizeof(PressMsg);
    case MsgType::PressAck:  return sizeof(PressAckMsg);
    case MsgType::MasterCmd: return sizeof(MasterCmdMsg);
  }
  return 0;
}

const Header* validate(const uint8_t* data, size_t len) {
  if (data == nullptr || len < sizeof(Header)) return nullptr;
  const Header* h = reinterpret_cast<const Header*>(data);
  if (h->magic != PROTOCOL_MAGIC || h->version != PROTOCOL_VERSION) return nullptr;
  if (expectedSize(h->type) != len) return nullptr;
  return h;
}

const char* toString(GameState s) {
  switch (s) {
    case GameState::Idle:      return "IDLE";
    case GameState::Running:   return "RUNNING";
    case GameState::Answering: return "ANSWERING";
    case GameState::Timeout:   return "TIMEOUT";
  }
  return "?";
}

const char* toString(MsgType t) {
  switch (t) {
    case MsgType::Ping:      return "PING";
    case MsgType::State:     return "STATE";
    case MsgType::Press:     return "PRESS";
    case MsgType::PressAck:  return "PRESS_ACK";
    case MsgType::MasterCmd: return "MASTER_CMD";
  }
  return "?";
}

}  // namespace quiz
