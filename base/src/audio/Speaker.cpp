#include "Speaker.h"

#include <ESP_I2S.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <math.h>

#include "pins.h"

// ES8311 register sequence follows Espressif's esp_codec_dev es8311 driver
// (Apache-2.0) as used by the Waveshare BSP: slave mode, no MCLK pin (the
// internal clock is derived from BCLK x 8), 16-bit Philips I2S, DAC only.
namespace {
constexpr uint32_t SAMPLE_RATE   = 16000;  // BCLK = 32 x fs = 512 kHz
constexpr int16_t  AMPLITUDE     = 12000;  // of 32767; overall loudness also set by DAC_VOLUME
constexpr uint8_t  DAC_VOLUME    = 0xBF;   // ES8311 REG32: 0xBF = 0 dB, 0.5 dB per step
constexpr uint32_t FADE_MS       = 4;      // ramp in/out to avoid clicks
constexpr size_t   CHUNK_FRAMES  = 256;
constexpr size_t   QUEUE_LEN     = 16;   // tones and pauses; P4's four beeps take 7

struct Tone {
  uint16_t freqHz;
  uint16_t durationMs;
};

I2SClass s_i2s;
}  // namespace

bool Speaker::writeReg(uint8_t reg, uint8_t value) {
  m_wire->beginTransmission(ES8311_I2C_ADDR);
  m_wire->write(reg);
  m_wire->write(value);
  return m_wire->endTransmission() == 0;
}

bool Speaker::readReg(uint8_t reg, uint8_t& value) {
  m_wire->beginTransmission(ES8311_I2C_ADDR);
  m_wire->write(reg);
  if (m_wire->endTransmission(false) != 0) return false;
  if (m_wire->requestFrom((uint8_t)ES8311_I2C_ADDR, (uint8_t)1) != 1) return false;
  value = m_wire->read();
  return true;
}

bool Speaker::updateReg(uint8_t reg, uint8_t keepMask, uint8_t setBits) {
  uint8_t v;
  if (!readReg(reg, v)) return false;
  return writeReg(reg, (v & keepMask) | setBits);
}

bool Speaker::initCodec() {
  uint8_t id1 = 0, id2 = 0;
  if (!readReg(0xFD, id1) || !readReg(0xFE, id2)) {
    Serial.println("[speaker] ES8311 not responding");
    return false;
  }
  Serial.printf("[speaker] ES8311 chip id %02X%02X\n", id1, id2);

  bool ok = true;
  // --- open ---
  ok &= writeReg(0x0D, 0xFA);  // power down analog while configuring
  ok &= writeReg(0x44, 0x08);  // I2C noise immunity (written twice, as in the driver)
  ok &= writeReg(0x44, 0x08);
  ok &= writeReg(0x01, 0x30);
  ok &= writeReg(0x02, 0x00);
  ok &= writeReg(0x03, 0x10);
  ok &= writeReg(0x16, 0x24);
  ok &= writeReg(0x04, 0x10);
  ok &= writeReg(0x05, 0x00);
  ok &= writeReg(0x0B, 0x00);
  ok &= writeReg(0x0C, 0x00);
  ok &= writeReg(0x10, 0x1F);
  ok &= writeReg(0x11, 0x7F);
  ok &= writeReg(0x00, 0x80);  // slave mode
  ok &= writeReg(0x01, 0xBF);  // clocks on, internal MCLK from BCLK
  ok &= updateReg(0x06, (uint8_t)~0x20, 0x00);  // BCLK not inverted
  ok &= writeReg(0x13, 0x10);
  ok &= writeReg(0x1B, 0x0A);
  ok &= writeReg(0x1C, 0x6A);
  ok &= writeReg(0x44, 0x58);

  // --- sample format: 16 bit, Philips I2S ---
  ok &= updateReg(0x09, 0xFC, 0x0C);
  ok &= updateReg(0x0A, 0xFC, 0x0C);

  // --- clocks for 16 kHz (coefficient row mclk = 256 fs: pre_div 1,
  //     BCLK multiplier x8, adc/dac div 1, adc osr 0x10, dac osr 0x20, lrck 0x00FF, bclk div 4) ---
  ok &= updateReg(0x02, 0x07, (0 << 5) | (3 << 3));
  ok &= writeReg(0x05, 0x00);
  ok &= updateReg(0x03, 0x80, 0x10);
  ok &= updateReg(0x04, 0x80, 0x20);
  ok &= updateReg(0x07, 0xC0, 0x00);
  ok &= writeReg(0x08, 0xFF);
  ok &= updateReg(0x06, 0xE0, 4 - 1);

  // --- start (DAC path) ---
  ok &= writeReg(0x00, 0x80);
  ok &= writeReg(0x01, 0xBF);
  ok &= updateReg(0x09, 0xBF, 0x00);  // enable serial data input
  ok &= updateReg(0x0A, 0xBF, 0x00);
  ok &= writeReg(0x17, 0xBF);
  ok &= writeReg(0x0E, 0x02);
  ok &= writeReg(0x12, 0x00);  // DAC power up
  ok &= writeReg(0x14, 0x1A);
  ok &= writeReg(0x0D, 0x01);  // analog power up
  ok &= writeReg(0x15, 0x40);
  ok &= writeReg(0x37, 0x08);
  ok &= writeReg(0x45, 0x00);

  // --- unmute + volume ---
  ok &= updateReg(0x31, 0x9F, 0x00);
  ok &= writeReg(0x32, DAC_VOLUME);

  if (!ok) Serial.println("[speaker] ES8311 register write failed");
  return ok;
}

bool Speaker::begin(TwoWire& wire) {
  m_wire = &wire;

  // Start I2S first: the codec runs from BCLK, so the clock must be present.
  s_i2s.setPins(PIN_I2S_BCLK, PIN_I2S_WS, PIN_I2S_DOUT, -1, -1);
  if (!s_i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("[speaker] I2S init failed");
    return false;
  }
  if (!initCodec()) return false;

  m_queue = xQueueCreate(QUEUE_LEN, sizeof(Tone));
  if (!m_queue) return false;
  if (xTaskCreate(taskEntry, "speaker", 3072, this, 2, nullptr) != pdPASS) return false;

  m_ready = true;
  Serial.println("[speaker] ready");
  return true;
}

bool Speaker::beep(uint16_t freqHz, uint16_t durationMs) {
  if (!m_ready) return false;
  Tone t{freqHz, durationMs};
  return xQueueSend((QueueHandle_t)m_queue, &t, 0) == pdTRUE;
}

void Speaker::taskEntry(void* arg) {
  auto* self = static_cast<Speaker*>(arg);
  Tone  t;
  for (;;) {
    if (xQueueReceive((QueueHandle_t)self->m_queue, &t, portMAX_DELAY) == pdTRUE) self->playTone(t.freqHz, t.durationMs);
  }
}

void Speaker::playTone(uint16_t freqHz, uint16_t durationMs) {
  static int16_t buf[CHUNK_FRAMES * 2];  // interleaved L/R

  const uint32_t total = (uint32_t)SAMPLE_RATE * durationMs / 1000;
  const uint32_t fade  = SAMPLE_RATE * FADE_MS / 1000;
  const float    step  = 2.0f * (float)M_PI * freqHz / SAMPLE_RATE;
  float          phase = 0;

  for (uint32_t n = 0; n < total;) {
    size_t frames = min<uint32_t>(CHUNK_FRAMES, total - n);
    for (size_t i = 0; i < frames; i++, n++) {
      float gain = 1.0f;
      if (n < fade) gain = (float)n / fade;
      else if (total - n < fade) gain = (float)(total - n) / fade;
      int16_t s      = (int16_t)(AMPLITUDE * gain * sinf(phase));
      buf[2 * i]     = s;
      buf[2 * i + 1] = s;
      phase += step;
      if (phase > 2.0f * (float)M_PI) phase -= 2.0f * (float)M_PI;
    }
    s_i2s.write((const uint8_t*)buf, frames * 2 * sizeof(int16_t));
  }
  // Idle output is cleared to silence by the I2S driver (auto_clear).
}
