#include "St7796.h"

#include <driver/spi_master.h>
#include <esp_lcd_panel_io_interface.h>

#include "pins.h"

bool St7796::onColorDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void* user) {
  auto* self = static_cast<St7796*>(user);
  if (self->m_onDone) self->m_onDone(self->m_ctx);
  return false;
}

bool St7796::command(uint8_t cmd, const uint8_t* data, size_t len) {
  return esp_lcd_panel_io_tx_param(m_io, cmd, data, len) == ESP_OK;
}

bool St7796::begin(DoneCallback onDone, void* ctx) {
  m_onDone = onDone;
  m_ctx    = ctx;

  spi_bus_config_t bus = {};
  bus.sclk_io_num     = PIN_LCD_SCLK;
  bus.mosi_io_num     = PIN_LCD_MOSI;
  bus.miso_io_num     = PIN_LCD_MISO;
  bus.quadwp_io_num   = -1;
  bus.quadhd_io_num   = -1;
  bus.max_transfer_sz = LCD_PANEL_HEIGHT * 60 * 2;  // longest line in any rotation
  esp_err_t err       = spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    Serial.printf("[lcd] SPI bus init failed: %s\n", esp_err_to_name(err));
    return false;
  }

  esp_lcd_panel_io_spi_config_t io = {};
  io.dc_gpio_num         = PIN_LCD_DC;
  io.cs_gpio_num         = PIN_LCD_CS;
  io.pclk_hz             = LCD_SPI_HZ;
  io.spi_mode            = 0;
  io.trans_queue_depth   = 10;
  io.on_color_trans_done = onColorDone;
  io.user_ctx            = this;
  io.lcd_cmd_bits        = 8;
  io.lcd_param_bits      = 8;
  err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io, &m_io);
  if (err != ESP_OK) {
    Serial.printf("[lcd] panel IO init failed: %s\n", esp_err_to_name(err));
    return false;
  }

  // Init sequence from the Waveshare ESP32-C5-Touch-LCD-3.5 BSP (Apache-2.0).
  command(0x01);  // software reset
  delay(20);
  command(0x11);  // sleep out
  delay(100);
  // MADCTL (BGR set): MX mirror, MY mirror, MV swap rows/columns.
  static const uint8_t MADCTL[4] = {
      0x48,  // 0: MX       -> portrait 320x480
      0x28,  // 1: MV       -> landscape 480x320
      0x88,  // 2: MY       -> portrait, upside down
      0xE8,  // 3: MX|MY|MV -> landscape, upside down
  };
  const uint8_t madctl = MADCTL[LCD_ROTATION & 3];
  const uint8_t colmod = 0x55;  // RGB565
  command(0x36, &madctl, 1);
  command(0x3A, &colmod, 1);

  static const struct {
    uint8_t cmd;
    uint8_t len;
    uint8_t data[14];
  } seq[] = {
      {0xF0, 1, {0xC3}},
      {0xF0, 1, {0x96}},
      {0xB4, 1, {0x01}},
      {0xB7, 1, {0xC6}},
      {0xE8, 8, {0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33}},
      {0xC1, 1, {0x06}},
      {0xC2, 1, {0xA7}},
      {0xC5, 1, {0x18}},
      {0xE0, 14, {0xF0, 0x09, 0x0B, 0x06, 0x04, 0x15, 0x2F, 0x54, 0x42, 0x3C, 0x17, 0x14, 0x18, 0x1B}},
      {0xE1, 14, {0xF0, 0x09, 0x0B, 0x06, 0x04, 0x03, 0x2D, 0x43, 0x42, 0x3B, 0x16, 0x14, 0x17, 0x1B}},
      {0xF0, 1, {0x3C}},
      {0xF0, 1, {0x69}},
  };
  for (const auto& s : seq) command(s.cmd, s.data, s.len);

  command(0x21);  // inversion on
  command(0x29);  // display on
  delay(120);
  return true;
}

bool St7796::drawArea(int x1, int y1, int x2, int y2, const void* pixels, size_t bytes) {
  uint8_t col[] = {(uint8_t)(x1 >> 8), (uint8_t)x1, (uint8_t)(x2 >> 8), (uint8_t)x2};
  uint8_t row[] = {(uint8_t)(y1 >> 8), (uint8_t)y1, (uint8_t)(y2 >> 8), (uint8_t)y2};
  if (!command(0x2A, col, sizeof col) || !command(0x2B, row, sizeof row)) return false;
  return esp_lcd_panel_io_tx_color(m_io, 0x2C, pixels, bytes) == ESP_OK;
}
