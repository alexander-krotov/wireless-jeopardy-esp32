#pragma once
#include <lvgl.h>

// Shared look and widget helpers for the base station screens.
namespace ui {

constexpr uint32_t COLOR_BG      = 0x0B1622;
constexpr uint32_t COLOR_HEADER  = 0x15283A;
constexpr uint32_t COLOR_BUTTON  = 0x2E4A66;
constexpr uint32_t COLOR_IDLE    = 0x1F3B57;
constexpr uint32_t COLOR_RUNNING = 0x1B5E20;
constexpr uint32_t COLOR_TIMEOUT = 0x7F1D1D;
constexpr uint32_t COLOR_OFFLINE = 0x37424D;
constexpr uint32_t COLOR_TEXT    = 0xFFFFFF;
constexpr uint32_t COLOR_MUTED   = 0x9FB3C8;

constexpr int HEADER_H = 40;

// A full-size screen (not yet loaded) with the common background.
lv_obj_t* makeScreen();
lv_obj_t* makeLabel(lv_obj_t* parent, const lv_font_t* font, uint32_t color);
lv_obj_t* makeBox(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color, int radius);
// Rounded button with a centred text label; cb gets `user` as event user data.
lv_obj_t* makeButton(lv_obj_t* parent, const char* text, int w, int h, const lv_font_t* font,
                     lv_event_cb_t cb, void* user);

}  // namespace ui
