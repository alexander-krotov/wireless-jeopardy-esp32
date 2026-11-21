# Architecture

## Base (`base/`)

- `game/GameStateMachine` - IDLE / RUNNING / ANSWERING / TIMEOUT, answer timer, winner selection.
- `comm/ConsoleManager` - tracks player and master consoles (MAC, last seen, battery).
- `ui/Display` - main screen (currently a Serial stub; LVGL screens go in `ui/screens/`).
- `audio/` - optional buzzer / sounds.
- `main.cpp` - glue: receive ESP-NOW -> update game -> broadcast state -> render.

## Player (`player/`)

- Learns the game state from base STATE broadcasts.
- Button press while RUNNING -> BUZZ with the reaction time measured on the console clock.
- Button on GPIO5 (active-low, pull-up), WS2812 on GPIO6.
- LED: green = armed, red blinking = pressed / waiting, red = winner, dim orange = someone else won,
  blue slow blink = no link to base.

## Master (`master/`)

- START (GPIO5) / RESET (GPIO7) buttons, active-low with pull-ups -> MASTER_CMD.
- WS2812 on GPIO6 mirrors the base state: dim white idle, green blinking running, yellow buzzed,
  red blinking timeout, blue double flash no link.

## Shared (`shared/lib/`)

- `QuizProtocol` - wire format (single source of truth).
- `EspNowLink` - ESP-NOW init on a fixed channel (forces 2.4 GHz on the dual-band C5), queued RX.
- `Button` - debounced button that timestamps the first edge.
- `QuizConfig` - channel, timings, player count.
- `ConsoleCommon` - `Battery` (ADC measurement) and `Pinger` (random 5-10 s PING with battery status), used by player and master.
- `ConsoleCommon/RgbLed` - WS2812 indicator with blink patterns (uses core 3.x `rgbLedWrite`).

## Open points

- Display driver and LVGL UI for the Waveshare board (`base/include/pins.h` pins are TODO).
- Fairness: optionally wait a few ms after the first BUZZ and pick the lowest `reactionUs`.
- Lock out a player who answered wrong for the rest of the question.
- Unicast + pairing instead of broadcast.
