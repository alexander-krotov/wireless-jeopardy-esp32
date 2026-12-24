# Architecture

## Base (`base/`)

- `game/GameStateMachine` - IDLE / RUNNING / ANSWERING / TIMEOUT, answer timer, judges every press
  (win / false start / ignored) by when it happened. P1 handicap: P1's press takes effect only after a set
  delay (0-3 s); the others can buzz meanwhile, and P1's press is dropped if the state changes first.
- `settings/Settings` - user settings persisted in NVS (answer time, start beep, countdown beeps, P1 handicap).
- `comm/ConsoleManager` - tracks player and master consoles (MAC, last seen, battery).
- `ui/Display` - LVGL on the ST7796 touch panel: game screen and settings screen (`ui/screens/`).
- `audio/Speaker` - ES8311 codec over I2S: non-blocking beeps (timer start, countdown, longer one at time up).
- `main.cpp` - glue: receive ESP-NOW -> update game -> broadcast state -> render.

## Player (`player/`)

- Sends every button press to the base (PRESS), whatever the game state; resends until acked.
  The base alone decides: win, false start or ignored.
- Uses base STATE broadcasts only to drive the LED.
- Power: CPU at 80 MHz, `loop()` yields 1 ms; receiver in modem sleep unless the console needs
  to hear the base (see `docs/protocol.md`, Player power).
- Button on GPIO5 (active-low, pull-up), WS2812 on GPIO6.
- LED: off = this player does not have the floor (timer state is not shown), blue fast blink = press not yet
  acked by the base, red = winner, blue slow blink = no link to base.

## Master (`master/`)

- START (GPIO5) / RESET (GPIO7) buttons, active-low with pull-ups -> MASTER_CMD.
- WS2812 on GPIO6: green blink for 3 s at startup, then off.
- Power: CPU at 80 MHz, `loop()` yields 1 ms; the receiver is fully on only until the base is found
  (or the link is in doubt), modem sleep otherwise.

## Shared (`shared/lib/`)

- `QuizProtocol` - wire format (single source of truth).
- `EspNowLink` - ESP-NOW init on a fixed channel (forces 2.4 GHz on the dual-band C5), queued RX.
- `Button` - debounced button that timestamps the first edge.
- `QuizConfig` - channel, timings, player count.
- `ConsoleCommon` - `Battery` (ADC measurement), `Pinger` (random 5-10 s PING with battery status) and `BaseLink`
  (base MAC, link liveness, receiver power save), used by player and master.
- `ConsoleCommon/RgbLed` - WS2812 indicator with blink patterns (uses core 3.x `rgbLedWrite`).

## Open points

- Display driver and LVGL UI for the Waveshare board (`base/include/pins.h` pins are TODO).
- Fairness: optionally wait a few ms after the first PRESS and pick the earliest press time (`ageUs` makes this possible).
- Lock out a player who answered wrong for the rest of the question.
