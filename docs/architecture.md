# Architecture

## Base (`base/`)

- `game/GameStateMachine` - IDLE / RUNNING / ANSWERING / TIMEOUT, answer timer, judges every press
  (win / false start / ignored) by when it happened.
- `comm/ConsoleManager` - tracks player and master consoles (MAC, last seen, battery).
- `ui/Display` - main screen (currently a Serial stub; LVGL screens go in `ui/screens/`).
- `audio/Speaker` - ES8311 codec over I2S: non-blocking beeps (last 4 s of the countdown, time up).
- `main.cpp` - glue: receive ESP-NOW -> update game -> broadcast state -> render.

## Player (`player/`)

- Sends every button press to the base (PRESS), whatever the game state; resends until acked.
  The base alone decides: win, false start or ignored.
- Uses base STATE broadcasts only to drive the LED.
- Button on GPIO5 (active-low, pull-up), WS2812 on GPIO6.
- LED: off = this player does not have the floor (timer state is not shown), blue fast blink = press not yet
  acked by the base, red = winner, blue slow blink = no link to base.

## Master (`master/`)

- START (GPIO5) / RESET (GPIO7) buttons, active-low with pull-ups -> MASTER_CMD.
- WS2812 on GPIO6 is an activity light: off, with a short white flash after every frame sent
  (START / RESET and pings).

## Shared (`shared/lib/`)

- `QuizProtocol` - wire format (single source of truth).
- `EspNowLink` - ESP-NOW init on a fixed channel (forces 2.4 GHz on the dual-band C5), queued RX.
- `Button` - debounced button that timestamps the first edge.
- `QuizConfig` - channel, timings, player count.
- `ConsoleCommon` - `Battery` (ADC measurement) and `Pinger` (random 5-10 s PING with battery status), used by player and master.
- `ConsoleCommon/RgbLed` - WS2812 indicator with blink patterns (uses core 3.x `rgbLedWrite`).

## Open points

- Display driver and LVGL UI for the Waveshare board (`base/include/pins.h` pins are TODO).
- Fairness: optionally wait a few ms after the first PRESS and pick the earliest press time (`ageUs` makes this possible).
- Lock out a player who answered wrong for the rest of the question.
- Unicast for PING / MASTER_CMD as well (PRESS already goes unicast once the base is known).
