#pragma once
// Player console wiring - LilyGO Mini D1 Plus (ESP32-C3).

#define PIN_BUZZER_BUTTON    5    // active-low, internal pull-up
#define PIN_STATUS_LED       6    // WS2812 indicator

// Battery voltage sense. -1 = not wired (ping reports battery "unknown").
// TODO: set to the ADC pin of the battery divider and the divider ratio.
#define PIN_BATTERY_ADC      -1
#define BATTERY_DIVIDER      2.0f
