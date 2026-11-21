#pragma once
#include <Arduino.h>
#include <esp_lcd_panel_io.h>

// ST7796 320x480 panel on SPI2 via the ESP-IDF esp_lcd panel IO.
// Pixel transfers are asynchronous (DMA); `onDone` is called from ISR
// context when a transfer finished.
class St7796 {
 public:
  using DoneCallback = void (*)(void* ctx);

  bool begin(DoneCallback onDone, void* ctx);
  // Send an RGB565 (byte-swapped) area; returns immediately, onDone fires later.
  bool drawArea(int x1, int y1, int x2, int y2, const void* pixels, size_t bytes);

 private:
  bool command(uint8_t cmd, const uint8_t* data = nullptr, size_t len = 0);
  static bool onColorDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void* user);

  esp_lcd_panel_io_handle_t m_io = nullptr;
  DoneCallback              m_onDone = nullptr;
  void*                     m_ctx    = nullptr;
};
