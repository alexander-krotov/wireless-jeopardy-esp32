#pragma once
// Player console wiring - LilyGO Mini D1 Plus (ESP32-C3).

#define PIN_BUZZER_BUTTON    5    // active-low, internal pull-up
#define PIN_STATUS_LED       6    // WS2812 indicator

// Battery voltage sense: on-board 2:1 divider (2 x 100k) from the Li-ion cell
// to GPIO2 (measured on a V1.3 board). -1 = not wired (battery "unknown").
#define PIN_BATTERY_ADC      2
#define BATTERY_DIVIDER      2.0f
