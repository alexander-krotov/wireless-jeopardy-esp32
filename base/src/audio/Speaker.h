#pragma once
#include <Arduino.h>
#include <Wire.h>

// Built-in speaker: ES8311 codec (I2C control, I2S data) driving the on-board
// amplifier. The amplifier enable (EXIO5) is switched on by BoardIO.
//
// beep() is non-blocking: tones are queued and played by a background task,
// so the game loop, display and ESP-NOW keep running.
class Speaker {
 public:
  // Call after the shared I2C bus is up (Display::begin starts it).
  bool begin(TwoWire& wire);
  // Queue a sine tone (freqHz 0 = a pause). Returns false if the speaker is not ready or the queue is full.
  bool beep(uint16_t freqHz, uint16_t durationMs);
  bool ready() const { return m_ready; }

 private:
  bool initCodec();
  bool writeReg(uint8_t reg, uint8_t value);
  bool readReg(uint8_t reg, uint8_t& value);
  bool updateReg(uint8_t reg, uint8_t keepMask, uint8_t setBits);
  static void taskEntry(void* self);
  void        playTone(uint16_t freqHz, uint16_t durationMs);

  TwoWire* m_wire  = nullptr;
  void*    m_queue = nullptr;  // QueueHandle_t
  bool     m_ready = false;
};
