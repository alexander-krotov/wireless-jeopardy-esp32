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

Protocol version 2.

| Type       | Direction        | Payload                                   | When                              |
|------------|------------------|-------------------------------------------|-----------------------------------|
| PING       | console -> base  | batteryPercent, batteryMv, flags, uptimeS | at boot (0-1 s), then random 5-10 s |
| STATE      | base -> all      | state, roundId, winnerId, remainingMs     | on change + every 250 ms          |
| PRESS      | player -> base   | pressId, ageUs                            | on every button press, any state; resent until acked |
| PRESS_ACK  | base -> player   | playerId, pressId                         | for every PRESS copy received     |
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
- Consoles send PING unicast to the base once they know its MAC; the ESP-NOW link-level
  ACK tells them the base is alive while their receiver sleeps (see Console power below).
- Consoles consider the base lost after `BASE_LINK_TIMEOUT_MS` (1.5 s) without STATE while
  their receiver is fully on.

## PRESS (player button)

Player consoles do not look at the game state before sending: every press is sent at once and
the base alone decides what it means. This keeps the console simple and removes the
dependency on the console having received the latest STATE.

| Field   | Type   | Notes                                                                 |
|---------|--------|-----------------------------------------------------------------------|
| pressId | uint16 | per-console press counter; random start at boot                       |
| ageUs   | uint32 | console clock: time from the button edge to sending this copy         |

- The console sends the first copy immediately, then resends every 15 ms (at most 8 copies)
  until a PRESS_ACK with the same `pressId` arrives.
- Copies go unicast to the base MAC once the console has heard the base (ESP-NOW link-level
  ACK + retransmissions), broadcast before that.
- The base acks every copy, but evaluates each `pressId` only once (duplicate copies ignored).
- The base reconstructs the press time on its own clock: `pressedAt = rxTime - ageUs`
  (`rxTime` is taken in the receive callback). Presses are judged by when they happened:
  a press that happened before the current state began is ignored.

## Base rules for a press

| Base state | Result                                                                  |
|------------|-------------------------------------------------------------------------|
| RUNNING    | first press wins -> ANSWERING                                           |
| IDLE       | false start -> ANSWERING, "false start" shown under the player number    |
| TIMEOUT    | ignored for the first 500 ms (late press), then false start             |
| ANSWERING  | ignored                                                                 |

- ANSWERING lasts 5 s, then the base returns to IDLE by itself. START is ignored meanwhile; RESET returns to IDLE at once.

## Sequence

```
Master        Base                       Player n
  |--START----->|                            |
  |             |--STATE(RUNNING,r)--------->|  (LED stays off)
  |             |                            |<- button
  |             |<-------PRESS(id, age)------|  (resent every 15 ms until acked)
  |             |--PRESS_ACK(n, id)--------->|
  |             |--STATE(ANSWERING,win=n)--->|  red LED (winner)
  |<--STATE-----|                            |
  |             |   ... 5 s or RESET ...     |
  |             |--STATE(IDLE)-------------->|
```

## Reliability

- Base re-broadcasts STATE periodically, so lost packets are repaired within 250 ms.
- PRESS is resent until acknowledged (see above); unicast adds ESP-NOW link-level retries.
- MASTER_CMD goes unicast to the base once the master knows its MAC (link-level retries), broadcast
  before that. There is no application-level ack.

## Console power

A console's receiver is fully on only while it needs to hear the base: until the base is found,
after a unicast to the base went unacknowledged, and for a player also for 3 s after a press
and while it holds the floor (ANSWERING with its id). The master needs nothing more.
Otherwise the radio is in modem sleep (wakes 10 ms per second) and the base counts as alive
while ping ACKs keep arriving (link lost after 25 s without one). Sending never waits for the
radio, so PRESS and MASTER_CMD are not delayed.

## USB commands

Not ESP-NOW: a computer on the base's USB port can send commands as text over the same serial
connection (115200 baud) that carries the log. One command per line, upper case, ending with LF or CR LF.

| Line    | Effect                                 | First log line in reply |
|---------|----------------------------------------|-------------------------|
| `START` | same as the START button of the master | `[usb] START`           |
| `RESET` | same as the RESET button of the master | `[usb] RESET`           |

Anything else is answered with `[usb] unknown command`. The reply only confirms that the command arrived;
the `[game]` line after it tells what happened (e.g. `START ignored: timer already running`).
The master console keeps working as usual next to the computer.
