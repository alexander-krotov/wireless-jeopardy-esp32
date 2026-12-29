# Architecture

## Base (`base/`)

- `game/GameStateMachine` - IDLE / RUNNING / ANSWERING / TIMEOUT, answer timer, judges every press
  (win / false start / ignored) by when it happened. P1 handicap: P1's press takes effect only after a set
  delay (0-1000 ms in 50 ms steps); the others can buzz meanwhile, and P1's press is dropped if the state changes first.
  If another player wins although P1 pressed earlier, the game screen notes "P1 was first by N ms".
- `settings/Settings` - user settings persisted in NVS (answer time, start beep, countdown beeps,
  player number beeps, P1 handicap).
- `comm/ConsoleManager` - tracks player and master consoles (MAC, last seen, battery).
- `ui/Display` - LVGL on the ST7796 touch panel: game screen and settings screen (`ui/screens/`).
- `audio/Speaker` - ES8311 codec over I2S: non-blocking beeps (timer start, countdown, longer one at time up;
  the answering player's number is given by the number of beeps: P1 one, P4 four; one for everybody if switched off in settings).
- `lamp/WizLamp` - WiZ smart lamp on the base's WiFi access point (see below).
- `main.cpp` - glue: receive ESP-NOW and USB commands (`docs/protocol.md`) -> update game -> broadcast state -> render -> lamp colour.

### WiFi access point and WiZ lamp

- The base runs a WiFi access point, SSID `Jeopardy`, password `buzzbuzz` (constants in `main.cpp`),
  next to ESP-NOW (`EspNowLink::startAccessPoint`). It must share the ESP-NOW channel (`QuizConfig::WIFI_CHANNEL`,
  2.4 GHz only); ESP-NOW keeps using the station interface and its MAC, so the consoles see no change.
  Clients get 192.168.4.x by DHCP; the base is 192.168.4.1.
- Devices joining / leaving the access point are logged (`[wifi]` lines).
- The lamp is put on the network with the WiZ app: join the phone to `Jeopardy` and pick that network when
  adding the lamp. "Allow local communication" (WiZ app, security settings) must stay on (default).
- Control uses the lamp's local UDP JSON protocol on port 38899 (not officially documented; see pywizlight):
  - search: `getSystemConfig` broadcast every 5 s while any device is on the access point; the reply gives
    the lamp's MAC, module and firmware. A lamp that stops answering for ~16 s is logged as lost.
  - colour: `setPilot` with `state`, `r`, `g`, `b`, `dimming`; off: `setPilot` with `"state":false`.
    Fire-and-forget, each command sent once more 150 ms later in case a packet is lost.
- Behaviour: when a lamp is found, a colour test shows each player's colour for 1 s. Then the lamp shows the
  answering player's colour while their number is on screen and is off otherwise. Lamp colours
  (`LAMP_COLORS` in `main.cpp`) are saturated versions of the screen's player colours.
- Only one lamp is supported: with several lamps answering, control would jump between them.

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
- `EspNowLink` - ESP-NOW init on a fixed channel (forces 2.4 GHz on the dual-band C5), queued RX; optional
  WiFi access point on the same channel.
- `Button` - debounced button that timestamps the first edge.
- `QuizConfig` - channel, timings, player count.
- `ConsoleCommon` - `Battery` (ADC measurement), `Pinger` (random 5-10 s PING with battery status) and `BaseLink`
  (base MAC, link liveness, receiver power save), used by player and master.
- `ConsoleCommon/RgbLed` - WS2812 indicator with blink patterns (uses core 3.x `rgbLedWrite`).

## Open points

- Fairness: optionally wait a few ms after the first PRESS and pick the earliest press time (`ageUs` makes this possible).
- Lock out a player who answered wrong for the rest of the question.
