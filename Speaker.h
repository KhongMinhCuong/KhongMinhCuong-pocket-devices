#pragma once
// Board speaker: ES8311 DAC (I2C 0x18) + NS4150B amplifier (enable = GPIO7) on the shared I2S bus.
// Register sequence follows Espressif's es8311 driver (Apache-2.0, esp-bsp). Slave mode, I2S 16 bit, MCLK 256*fs from GPIO8.
#include "Audio.h"
#define ES8311_ADDR 0x18
extern I2SClass mic;                       // the same I2S peripheral object serves the mic and the speaker (never both at once)
bool spkOk = false, spkOn = false;
uint8_t soundVolume = 60;                  // 0..100, saved in flash, shared by every mode that makes sound
volatile bool soundToBoard = false;   // default: the sound comes from the connected phone / computer (the page tells the board otherwise with "sound:board")
volatile bool soundActive = false;   // soundActive: the speaker is producing sound right now (the compass ignores its field then)
TaskHandle_t spkTaskHandle = nullptr; volatile bool spkRun = false;
au::Mix audioMix; au::Synth synth;

bool es8311Write(uint8_t r, uint8_t v) { return i2cWrite(ES8311_ADDR, r, v); }
bool es8311Init(uint32_t rate) {
  Wire.beginTransmission(ES8311_ADDR); if (Wire.endTransmission() != 0) return false;
  // clock row for MCLK 256*fs: 22050 Hz is not in the chip's table, so the speaker runs at 24 kHz (MCLK 6.144 MHz) and the synth is told so
  struct Row { uint8_t preDiv, preMulti, adcDiv, dacDiv, fsMode, lrckH, lrckL, bclkDiv, adcOsr, dacOsr; };
  const Row r = {0x01, 0x00, 0x01, 0x01, 0x00, 0x00, 0xff, 0x04, 0x10, 0x10};   // 6144000 Hz / 24000 Hz
  if (rate != 24000) return false;
  bool ok = true;
  ok &= es8311Write(0x00, 0x1F); delay(20); ok &= es8311Write(0x00, 0x00); ok &= es8311Write(0x00, 0x80);
  ok &= es8311Write(0x01, 0x3F);                                          // all clocks on, MCLK from the pin
  ok &= es8311Write(0x02, ((r.preDiv - 1) << 5) | (r.preMulti << 3));
  ok &= es8311Write(0x03, (r.fsMode << 6) | r.adcOsr); ok &= es8311Write(0x04, r.dacOsr);
  ok &= es8311Write(0x05, ((r.adcDiv - 1) << 4) | (r.dacDiv - 1));
  ok &= es8311Write(0x06, r.bclkDiv - 1); ok &= es8311Write(0x07, r.lrckH); ok &= es8311Write(0x08, r.lrckL);
  uint8_t b = 0; if (i2cRead(ES8311_ADDR, 0x00, &b, 1)) ok &= es8311Write(0x00, b & 0xBF);   // slave serial port
  ok &= es8311Write(0x09, 0x0C); ok &= es8311Write(0x0A, 0x0C);                               // 16 bit in / out
  ok &= es8311Write(0x0D, 0x01); ok &= es8311Write(0x0E, 0x02); ok &= es8311Write(0x12, 0x00); ok &= es8311Write(0x13, 0x10);
  ok &= es8311Write(0x1C, 0x6A); ok &= es8311Write(0x37, 0x08);
  return ok;
}
void es8311Volume(uint8_t vol) { int v = vol > 100 ? 100 : vol; es8311Write(0x32, v == 0 ? 0 : (v * 256 / 100) - 1); }
void es8311Mute(bool m) { uint8_t r = 0; i2cRead(ES8311_ADDR, 0x31, &r, 1); es8311Write(0x31, m ? (r | 0x60) : (r & ~0x60)); }

constexpr uint32_t SPK_RATE = 24000;
// Output stage gain after the synth: the DAC volume register stays high (clean signal), loudness is the synth's volume curve.
void spkTask(void *) {
  int16_t mono[240], st[480];
  for (;;) {
    if (!spkRun) { spkTaskHandle = nullptr; vTaskDelete(nullptr); }
    synth.rate = SPK_RATE;
    float vol = soundToBoard ? soundVolume / 100.0f : 0.0f;
    synth.render(audioMix, vol, mono, 240);
    for (int i = 0; i < 240; ++i) { st[2 * i] = mono[i]; st[2 * i + 1] = mono[i]; }
    { int peak = 0; for (int i = 0; i < 240; i += 8) { int v = mono[i] < 0 ? -mono[i] : mono[i]; if (v > peak) peak = v; } soundActive = peak > 400; }   // the compass ignores its field while the speaker is producing sound
    mic.write((const uint8_t *)st, sizeof st);     // blocks until the DMA has room: this paces the task at the sample rate
  }
}
bool speakerStart() {
  if (spkOn) return true;
  if (!imuOk && !spkOk) { /* i2c is initialised in feedSetup() */ }
  if (!es8311Init(SPK_RATE)) { Serial.println("SPK es8311 init failed (no speaker chip answered)"); return false; }
  mic.setPins(I2S_BCLK, I2S_WS, I2S_DOUT, -1, I2S_MCLK);
  if (!mic.begin(I2S_MODE_STD, SPK_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) { Serial.println("SPK i2s begin failed"); return false; }
  es8311Volume(90); es8311Mute(false);
  digitalWrite(PA_CTRL, HIGH);                 // amplifier on
  spkOn = true; spkRun = true;
  if (!spkTaskHandle) xTaskCreatePinnedToCore(spkTask, "spk", 4096, nullptr, 3, &spkTaskHandle, 1);
  Serial.println("SPK started");
  return true;
}
void speakerStop() {
  if (!spkOn) return;
  spkRun = false; for (int i = 0; i < 40 && spkTaskHandle; ++i) delay(5);
  digitalWrite(PA_CTRL, LOW); es8311Mute(true); mic.end(); spkOn = false;
}
void loadSound() { soundVolume = preferences.getUChar("snd", 60); if (soundVolume > 100) soundVolume = 60; }
void saveSound() { preferences.putUChar("snd", soundVolume); }
