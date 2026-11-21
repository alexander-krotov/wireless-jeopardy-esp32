#pragma once
// Pin map for the Waveshare ESP32-C5-Touch-LCD-3.5
// (ESP32-C5-WROOM-1U, 32 MB flash, 8 MB PSRAM).
// Source: waveshareteam/ESP32-C5-Touch-LCD-3.5, examples/arduino/examples/07_lvgl_demo.

// ---- LCD: ST7796, SPI, 320 x 480 portrait, RGB565 ----
#define LCD_WIDTH       320
#define LCD_HEIGHT      480
#define PIN_LCD_SCLK    6
#define PIN_LCD_MOSI    7
#define PIN_LCD_MISO    2
#define PIN_LCD_CS      8
#define PIN_LCD_DC      5
#define LCD_SPI_HZ      60000000
// LCD reset and backlight are NOT on GPIOs - they go through the IO expander below.

// ---- Shared I2C bus (IO expander, touch, AXP2101, RTC, IMU, codec) ----
#define PIN_I2C_SDA     27
#define PIN_I2C_SCL     26
#define I2C_FREQ_HZ     400000

// ---- IO expander: CH32V003 co-processor at 0x24 ----
#define EXIO_I2C_ADDR       0x24
#define EXIO_REG_MODE       0x02   // direction, bit = 1 -> output
#define EXIO_REG_OUTPUT     0x03   // output levels
#define EXIO_REG_PWM        0x05   // LCD backlight PWM, 0..255
#define EXIO_TP_RST         0      // touch reset (active low)
#define EXIO_LCD_RST        1      // LCD reset (active low)
#define EXIO_POWER          5      // peripheral power enable

// ---- Touch: FT6336 ----
#define TOUCH_I2C_ADDR  0x38
#define PIN_TOUCH_INT   3
// Touch coordinates map 1:1 to the 320 x 480 portrait display (no swap/mirror).
