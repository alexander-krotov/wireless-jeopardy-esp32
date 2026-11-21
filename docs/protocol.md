# ESP-NOW Protocol

Defined in `shared/lib/QuizProtocol/src/QuizProtocol.h`. All messages are packed structs
starting with a common header. Every node uses the same Wi-Fi channel (`QuizConfig::WIFI_CHANNEL`).

## Header

| Field       | Type     | Notes                                   |
|-------------|----------|-----------------------------------------|
| magic       | uint16   | `0x515A` ("QZ")                         |
| version     | uint8    | `PROTOCOL_VERSION`, rejected if differs |
| type        | uint8    | `MsgType`                               |
| senderRole  | uint8    | Base / Player / Master                  |
| senderId    | uint8    | player 1..4, otherwise 0                |
| seq         | uint16   | per-sender sequence number              |

## Messages

| Type       | Direction        | Payload                                   | When                              |
|------------|------------------|-------------------------------------------|-----------------------------------|
| PING       | console -> base  | batteryPercent, batteryMv, flags, uptimeS | at boot (0-1 s), then random 5-10 s |
| STATE      | base -> all      | state, roundId, winnerId, remainingMs     | on change + every 250 ms          |
| BUZZ       | player -> base   | roundId, reactionUs                       | on press while RUNNING (+retries) |
| MASTER_CMD | master -> base   | START / RESET                             | on button press                   |

## PING (liveness + battery)

| Field          | Type   | Notes                                                    |
|----------------|--------|----------------------------------------------------------|
| batteryPercent | uint8  | 0..100, `0xFF` = unknown                                 |
| batteryMv      | uint16 | battery voltage in mV, `0` = unknown                     |
| flags          | uint8  | bit0 `PING_FLAG_CHARGING`, bit1 `PING_FLAG_LOW_BATT`     |
| uptimeS        | uint32 | seconds since console boot; a decrease = console rebooted |

- Interval is random in `[PING_INTERVAL_MIN_MS, PING_INTERVAL_MAX_MS]` (5-10 s) so
  consoles don't transmit in lock-step.
- The base marks a console offline after `CONSOLE_TIMEOUT_MS` (25 s) without any packet.
- Consoles consider the base lost after `BASE_LINK_TIMEOUT_MS` (1.5 s) without STATE.

## Sequence

```
Master        Base                     Player n
  |--START----->|                          |
  |             |--STATE(RUNNING,r)------->|  green LED on, start reaction clock
  |             |                          |<- button
  |             |<-------BUZZ(r, us)-------|
  |             |--STATE(ANSWERING,win=n)->|  red LED on (winner)
  |<--STATE-----|                          |
  |--RESET----->|--STATE(IDLE)------------>|
```

## Reliability

- Base re-broadcasts STATE periodically, so lost packets are repaired within 250 ms.
- Players resend BUZZ up to 3 times (20 ms apart) until the state leaves RUNNING.
- `roundId` lets the base ignore late buzzes from a previous round.
- TODO: learn the base MAC and switch console -> base traffic to unicast (ESP-NOW ACKs).
