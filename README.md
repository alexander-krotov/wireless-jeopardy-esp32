# Jeopardy-style Quiz Buzzer System

| Device         | Hardware                                    | Firmware  | Count |
|----------------|---------------------------------------------|-----------|-------|
| Base module    | [Waveshare ESP32-C5-Touch-LCD-3.5][base-hw] | `base/`   | 1     |
| Player console | [LilyGO Mini D1 Plus (ESP32-C3)][mini-hw]   | `player/` | 4     |
| Quiz master    | [LilyGO Mini D1 Plus (ESP32-C3)][mini-hw]   | `master/` | 1     |

[base-hw]: https://www.waveshare.com/esp32-c5-touch-lcd-3.5.htm
[mini-hw]: https://lilygo.cc/products/t-oi-plus?variant=42306652143797

All devices talk over **ESP-NOW** on a fixed 2.4 GHz channel (`shared/lib/QuizConfig`).

## Layout

```
shared/lib/      code shared by all firmwares (protocol, ESP-NOW wrapper, button, config)
base/            base module: game state machine, display, console tracking
player/          player console (envs player1..player4 set PLAYER_ID)
master/          quiz master console: START / RESET
tools/           host-side helper scripts
hardware/        wiring, enclosures, BOM
docs/            protocol and architecture notes
```

## Building

Open `jeopardy3.code-workspace` in VS Code with the PlatformIO extension, or use the CLI:

```sh
cd base   && pio run -t upload
cd player && pio run -e player1 -t upload     # repeat for player2..4
cd master && pio run -t upload
```

`tools/flash_all_players.ps1` flashes the four player consoles one after another.

## Game flow

1. Master presses **START** -> base starts the timer and broadcasts `RUNNING` (player LEDs stay off).
2. First player to press -> base shows the winner and beeps their number (P1 once ... P4 four times;
   a single beep if "Beep player number" is off in the settings), broadcasts `ANSWERING`; winner's LED turns red, the others stay off.
3. No press before the timer expires -> `TIMEOUT` (TIME UP), which returns to `IDLE` by itself after 4 s.
4. A press while no timer is running (before START, or on the TIME UP screen) -> the player gets the floor
   with a "false start" note.
5. The answering player is shown for 5 s, then the base returns to `IDLE` by itself.
6. **START** begins a new round (ignored while the timer is running or a player number is shown), **RESET** returns to `IDLE`.

START and RESET can also be sent to the base from a computer over USB, see [docs/protocol.md](docs/protocol.md).

See [docs/protocol.md](docs/protocol.md) and [docs/architecture.md](docs/architecture.md).
