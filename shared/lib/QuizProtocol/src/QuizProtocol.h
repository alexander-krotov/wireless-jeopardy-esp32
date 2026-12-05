#pragma once
#include <stddef.h>
#include <stdint.h>

// ESP-NOW wire protocol. This header is the single source of truth for
// every message exchanged between the base, the player consoles and the
// quiz master console. Bump PROTOCOL_VERSION on any incompatible change.
namespace quiz {

constexpr uint16_t PROTOCOL_MAGIC   = 0x515A;  // "QZ"
constexpr uint8_t  PROTOCOL_VERSION = 2;

enum class Role : uint8_t {
  Base   = 0,
  Player = 1,
  Master = 2,
};

enum class MsgType : uint8_t {
  Ping      = 1,  // console -> base   alive + battery, every 5..10 s (random)
  State     = 2,  // base    -> all    current game state (broadcast)
  Press     = 3,  // player  -> base   button pressed (any time; the base decides what it means)
  MasterCmd = 4,  // master  -> base   START / RESET
  PressAck  = 5,  // base    -> player PRESS received, stop resending
};

enum class GameState : uint8_t {
  Idle      = 0,  // waiting for the master to press START
  Running   = 1,  // timer running, buzzers armed
  Answering = 2,  // a player buzzed first; winnerId is valid
  Timeout   = 3,  // time ran out, nobody buzzed
};

enum class MasterCommand : uint8_t {
  Start = 1,
  Reset = 2,
};

struct __attribute__((packed)) Header {
  uint16_t magic;
  uint8_t  version;
  MsgType  type;
  Role     senderRole;
  uint8_t  senderId;  // player 1..MAX_PLAYERS, 0 for base / master
  uint16_t seq;       // per-sender sequence number
};

constexpr uint8_t  BATTERY_PERCENT_UNKNOWN = 0xFF;
constexpr uint16_t BATTERY_MV_UNKNOWN      = 0;

enum PingFlags : uint8_t {
  PING_FLAG_CHARGING  = 0x01,  // external power present / battery charging
  PING_FLAG_LOW_BATT  = 0x02,  // console considers its battery low
};

struct __attribute__((packed)) PingMsg {
  Header   hdr;
  uint8_t  batteryPercent;  // 0..100, BATTERY_PERCENT_UNKNOWN if not measured
  uint16_t batteryMv;       // battery voltage in mV, BATTERY_MV_UNKNOWN if not measured
  uint8_t  flags;           // PingFlags
  uint32_t uptimeS;         // seconds since console boot (detects reboots)
};

struct __attribute__((packed)) StateMsg {
  Header    hdr;
  GameState state;
  uint8_t   roundId;      // incremented on every START; stale buzzes are ignored
  uint8_t   winnerId;     // 0 = none
  uint32_t  remainingMs;  // remaining answer time while Running
};

// Sent on every button press regardless of game state, then resent until a
// PRESS_ACK with the same pressId arrives. Copies share the pressId, so the
// base evaluates each physical press once.
struct __attribute__((packed)) PressMsg {
  Header   hdr;
  uint16_t pressId;  // per-console press counter, random start at boot
  uint32_t ageUs;    // time from the button edge to sending this copy
};

struct __attribute__((packed)) PressAckMsg {
  Header   hdr;
  uint8_t  playerId;
  uint16_t pressId;
};

struct __attribute__((packed)) MasterCmdMsg {
  Header        hdr;
  MasterCommand cmd;
};

// Fill a header for an outgoing message (sets magic, version, seq).
void fillHeader(Header& h, MsgType type, Role role, uint8_t senderId);

// Expected on-air size of a message type, 0 if unknown.
size_t expectedSize(MsgType type);

// Returns a pointer to the header if the buffer holds a valid message of the
// right size for its type, nullptr otherwise.
const Header* validate(const uint8_t* data, size_t len);

const char* toString(GameState s);
const char* toString(MsgType t);

}  // namespace quiz
