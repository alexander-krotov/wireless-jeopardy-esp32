#pragma once
// Quiz master console wiring - LilyGO Mini D1 Plus (ESP32-C3).
// Buttons are active-low with internal pull-ups.

#define PIN_BTN_START        5    // TODO: swap with PIN_BTN_RESET if wired the other way
#define PIN_BTN_RESET        7
#define PIN_STATUS_LED       6    // WS2812 indicator, mirrors the game state

// Battery voltage sense: on-board 2:1 divider (2 x 100k) from the Li-ion cell
// to GPIO2 (measured on a V1.3 board). -1 = not wired (battery "unknown").
#define PIN_BATTERY_ADC      2
#define BATTERY_DIVIDER      2.0f
