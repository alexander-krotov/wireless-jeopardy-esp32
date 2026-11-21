// LVGL v8.4 configuration for the quiz base (ST7796 320x480, RGB565).
// Only the settings that differ from LVGL defaults are listed here;
// everything else falls back to lv_conf_internal.h.
#if 1
#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

// ---- Colour ----
#define LV_COLOR_DEPTH        16
#define LV_COLOR_16_SWAP      1     // ST7796 over SPI expects big-endian RGB565
#define LV_COLOR_SCREEN_TRANSP 1    // needed for transformed (zoomed) widgets' layers

// ---- Memory: use the system heap (with 8 MB PSRAM available) ----
#define LV_MEM_CUSTOM         1
#define LV_MEM_CUSTOM_INCLUDE <stdlib.h>
#define LV_MEM_CUSTOM_ALLOC   malloc
#define LV_MEM_CUSTOM_FREE    free
#define LV_MEM_CUSTOM_REALLOC realloc

// ---- Tick from Arduino millis() ----
#define LV_TICK_CUSTOM               1
#define LV_TICK_CUSTOM_INCLUDE       "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

#define LV_DISP_DEF_REFR_PERIOD 20
#define LV_INDEV_DEF_READ_PERIOD 20
#define LV_DPI_DEF              130

// ---- Logging ----
#define LV_USE_LOG      1
#define LV_LOG_LEVEL    LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF   1

// ---- Fonts ----
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT       &lv_font_montserrat_20

// ---- Not needed ----
#define LV_BUILD_EXAMPLES 0
#define LV_USE_DEMO_WIDGETS 0

#endif  // LV_CONF_H
#endif  // #if 1
