#pragma once
#include <stdint.h>

// Constants shared by base, player and master firmware.
// Changing anything here requires re-flashing ALL devices.
namespace QuizConfig {

// ESP-NOW channel. Must be a 2.4 GHz channel (1..13) and identical on all nodes.
constexpr uint8_t  WIFI_CHANNEL                 = 1;

constexpr uint8_t  MAX_PLAYERS                  = 4;

// Default time players have to buzz after the master presses START.
constexpr uint32_t DEFAULT_ANSWER_TIME_MS       = 10000;

// Consoles send a PING (alive + battery) at a random interval in this range.
// Randomising avoids consoles colliding on air in lock-step.
constexpr uint32_t PING_INTERVAL_MIN_MS         = 5000;
constexpr uint32_t PING_INTERVAL_MAX_MS         = 10000;

// Base marks a console offline when no packet arrived for this long
// (> 2 x PING_INTERVAL_MAX_MS so a single lost ping is tolerated).
constexpr uint32_t CONSOLE_TIMEOUT_MS           = 25000;

// Consoles consider the base lost when no STATE arrived for this long.
constexpr uint32_t BASE_LINK_TIMEOUT_MS         = 1500;

// Base re-broadcasts its state this often (and immediately on every change).
constexpr uint32_t STATE_BROADCAST_INTERVAL_MS  = 250;

constexpr uint32_t BUTTON_DEBOUNCE_MS           = 30;

}  // namespace QuizConfig
