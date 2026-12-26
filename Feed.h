#pragma once
// Tap-to-feed: QMI8658 IMU detects the tap, ES7210 stereo mics locate it.
// Everything hardware-related runs in one task on core 0; main loop only reads tapX.
#include <Wire.h>
#include <ESP_I2S.h>

// ---- Waveshare ESP32-S3-LCD-1.54 pins ----
#define I2C_SDA 42
#define I2C_SCL 41
#define I2S_MCLK 8
#define I2S_BCLK 9
#define I2S_WS 10
#define I2S_DIN 11
#define I2S_DOUT 12
#define PA_CTRL 7
#define ES7210_ADDR 0x40
#define IMU_ADDR_A 0x6B
#define IMU_ADDR_B 0x6A

// ---- Tuning (adjust via Serial, see feedCommand) ----
float TAP_JERK_G = 0.25f;      // min change in acceleration between samples to count as tap
float LAG_PX = 10.0f;          // screen px per sample of inter-mic delay
float RATIO_PX = 70.0f;        // screen px per unit of loudness imbalance (-1..1)
int MIC_SIGN = 1;              // MICFLIP flips left/right
bool micLog = false;
bool appModeIsGame();
void gameStart(); void gameStop(); void gamePrintStat(); void setGameDead(float dz, float full); void setGamePitch(float maxDeg, float fullDeg); void setGameStick(float expo, float response);
bool heartsOn = true, micEnabled = true;
uint8_t brightness = 100;
constexpr int MAXLAG = 24;     // samples (48 kHz)

// Smaller body = faster swimmer. Body width in px -> cruise speed in px/s.
// 24 px -> 22.7, 42 px -> 16, 84 px -> 9.6
float sizeSpeed(float widthPx) { return 1000.0f / (widthPx + 20); }
struct Food { float x, y, vy, phase, rest; bool active; };
constexpr int FOOD_MAX = 24;
constexpr float FOOD_FLOOR = 200;
Food food[FOOD_MAX] = {};
constexpr uint32_t FOOD_LIFE_MS = 5000;   // food lying on the floor
constexpr uint32_t HUNGER_RESET_MS = 40000;  // full creature gets hungry again after this
struct Heart { float x, y, age; bool active; };
Heart hearts[16] = {};
void spawnHeart(float x, float y) {
  if (!heartsOn) return;
  for (auto &h : hearts) if (!h.active) { h = {x, y, 0, true}; return; }
}
// Main creatures: large, small, octopus, crab. Max food each can eat before it is full.
const uint8_t MAIN_MAX[4] = {5, 3, 3, 4};
uint8_t mainFed[4] = {};
uint32_t mainFedAt[4] = {}, mainAteAt[4] = {};
bool mainFull(int i) { return mainFed[i] >= MAIN_MAX[i]; }
volatile bool tapPending = false;
volatile float tapX = 120;
volatile uint32_t tapCount = 0;
bool imuOk = false, micOk = false;
TaskHandle_t feedTaskHandle = nullptr;
uint8_t imuAddr = IMU_ADDR_A;
I2SClass mic;

bool i2cWrite(uint8_t a, uint8_t r, uint8_t v) {
  Wire.beginTransmission(a); Wire.write(r); Wire.write(v);
  return Wire.endTransmission() == 0;
}
bool i2cRead(uint8_t a, uint8_t r, uint8_t *buf, size_t n) {
  Wire.beginTransmission(a); Wire.write(r);
  if (Wire.endTransmission(false) != 0) return false;
  return Wire.requestFrom((int)a, (int)n) == (int)n && Wire.readBytes(buf, n) == n;
}

// A reset in the middle of an I2C transfer can leave a chip holding SDA low: every later read then fails ("imu=0"). The standard cure is up to 9 clock pulses on SCL until the chip lets go of SDA, then a STOP.
void i2cUnstick() {
  Wire.end(); pinMode(I2C_SDA, INPUT_PULLUP); pinMode(I2C_SCL, OUTPUT_OPEN_DRAIN); digitalWrite(I2C_SCL, HIGH);
  for (int i = 0; i < 9 && digitalRead(I2C_SDA) == LOW; ++i) { digitalWrite(I2C_SCL, LOW); delayMicroseconds(10); digitalWrite(I2C_SCL, HIGH); delayMicroseconds(10); }
  pinMode(I2C_SDA, OUTPUT_OPEN_DRAIN); digitalWrite(I2C_SDA, LOW); delayMicroseconds(10); digitalWrite(I2C_SCL, HIGH); delayMicroseconds(10); digitalWrite(I2C_SDA, HIGH); delayMicroseconds(10);   // STOP
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
}
bool imuInit() {
  uint8_t id = 0;
  for (uint8_t a : {IMU_ADDR_A, IMU_ADDR_B})
    if (i2cRead(a, 0x00, &id, 1) && id == 0x05) { imuAddr = a; break; }
  if (id != 0x05) return false;
  i2cWrite(imuAddr, 0x02, 0x60);  // auto-increment, big-endian off
  i2cWrite(imuAddr, 0x03, 0x33);  // accel +-16g, 1 kHz
  i2cWrite(imuAddr, 0x08, 0x01);  // accel on
  return true;
}
bool imuRead(float &x, float &y, float &z) {
  uint8_t b[6];
  if (!i2cRead(imuAddr, 0x35, b, 6)) return false;
  x = (int16_t)(b[0] | b[1] << 8) / 2048.0f;
  y = (int16_t)(b[2] | b[3] << 8) / 2048.0f;
  z = (int16_t)(b[4] | b[5] << 8) / 2048.0f;
  return true;
}

// ES7210 init, register sequence from Espressif esp-bsp (Apache-2.0), 48 kHz, MCLK 256*fs, I2S 16-bit.
bool micInit() {
  Wire.beginTransmission(ES7210_ADDR);
  if (Wire.endTransmission() != 0) return false;
  const uint8_t seq[][2] = {
    {0x00, 0xFF}, {0x00, 0x32}, {0x09, 0x30}, {0x0A, 0x30},
    {0x23, 0x2A}, {0x22, 0x0A}, {0x21, 0x2A}, {0x20, 0x0A},
    {0x11, 0x60}, {0x12, 0x00},          // I2S, 16 bit, no TDM
    {0x40, 0xC3}, {0x41, 0x70}, {0x42, 0x70},
    {0x43, 0x18}, {0x44, 0x18}, {0x45, 0x18}, {0x46, 0x18},  // gain 24 dB
    {0x47, 0x08}, {0x48, 0x08}, {0x49, 0x08}, {0x4A, 0x08},
    {0x07, 0x20}, {0x02, 0xC1}, {0x04, 0x01}, {0x05, 0x00},  // 12.288 MHz / 48 kHz
    {0x06, 0x04}, {0x4B, 0x0F}, {0x4C, 0x0F}, {0x00, 0x71}, {0x00, 0x41}};
  for (auto &s : seq) if (!i2cWrite(ES7210_ADDR, s[0], s[1])) return false;
  mic.setPins(I2S_BCLK, I2S_WS, -1, I2S_DIN, I2S_MCLK);
  return mic.begin(I2S_MODE_STD, 48000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
}

constexpr int RING = 2048;  // frames, ~42 ms
int16_t ringL[RING], ringR[RING];
uint32_t ringHead = 0;

// Tap features from the ring: onset, inter-mic lag (sub-sample), loudness ratio.
// Rejects clipped and too-quiet taps.
bool tapFeatures(uint32_t tapAt, float &lagOut, float &ratioOut, const char *&why) {
  auto L = [&](int32_t i) { return (int)ringL[(tapAt + i) & (RING - 1)]; };
  auto R = [&](int32_t i) { return (int)ringR[(tapAt + i) & (RING - 1)]; };
  int32_t lo = -700, hi = 500;
  float nb = 1; for (int i = lo; i < lo + 200; ++i) nb += abs(L(i)) + abs(R(i));
  nb /= 400;
  float thr = fmaxf(nb * 6, 250);
  int onset = 0x7fffffff;
  for (int i = lo; i < hi; ++i) if (abs(L(i)) > thr || abs(R(i)) > thr) { onset = i; break; }
  if (onset == 0x7fffffff) { why = "khong thay tieng go"; return false; }
  constexpr int N = 96;
  float mL = 0, mR = 0; int peak = 0;
  for (int i = 0; i < N; ++i) {
    int a = L(onset - 4 + i), b = R(onset - 4 + i);
    mL += a; mR += b; peak = max(peak, max(abs(a), abs(b)));
  }
  mL /= N; mR /= N;
  if (peak >= 31000) { why = "go qua manh (clip)"; return false; }
  if (peak < thr * 2) { why = "go qua nhe"; return false; }
  float eL = 1, eR = 1;
  for (int i = 0; i < N; ++i) { float a = L(onset - 4 + i) - mL, b = R(onset - 4 + i) - mR; eL += a * a; eR += b * b; }
  float corr[2 * MAXLAG + 1]; int bi = 0;
  for (int lag = -MAXLAG; lag <= MAXLAG; ++lag) {
    float sum = 0;
    for (int i = MAXLAG; i < N - MAXLAG; ++i) sum += (L(onset - 4 + i) - mL) * (R(onset - 4 + i + lag) - mR);
    corr[lag + MAXLAG] = sum;
    if (sum > corr[bi]) bi = lag + MAXLAG;
  }
  float lag = bi - MAXLAG;
  if (bi > 0 && bi < 2 * MAXLAG) {  // parabolic interpolation around the peak
    float y0 = corr[bi - 1], y1 = corr[bi], y2 = corr[bi + 1], d = y0 - 2 * y1 + y2;
    if (d < 0) lag += 0.5f * (y0 - y2) / d;
  }
  lagOut = lag;
  ratioOut = (sqrtf(eR) - sqrtf(eL)) / (sqrtf(eR) + sqrtf(eL));
  if (micLog) Serial.printf("TAP lag=%.2f ratio=%.2f peak=%d noise=%.0f\n", lagOut, ratioOut, peak, nb);
  return true;
}

// x = c0 + c1*lag + c2*ratio. Default from LAG_PX/RATIO_PX, replaced by calibration.
float calC[3] = {0, 0, 0};
bool calibrated = false;
float mapX(float lag, float ratio) {
  float x = calibrated ? calC[0] + calC[1] * lag + calC[2] * ratio
                       : W / 2.0f + MIC_SIGN * (-lag * LAG_PX + ratio * RATIO_PX);
  return fmaxf(12, fminf(W - 12, x));
}

#include <Preferences.h>
Preferences calPrefs;
constexpr float CAL_X[3] = {20, 120, 220};
constexpr int CAL_TAPS = 5;
volatile int calPoint = 0;  // 0 = off, 1..3 = which point to tap
volatile int calN = 0;
float calLag[3][CAL_TAPS], calRat[3][CAL_TAPS];
float lastTapX = 120;

float median5(const float *v) {
  float t[CAL_TAPS]; memcpy(t, v, sizeof t);
  for (int i = 1; i < CAL_TAPS; ++i) for (int j = i; j > 0 && t[j] < t[j - 1]; --j) { float x = t[j]; t[j] = t[j - 1]; t[j - 1] = x; }
  return t[CAL_TAPS / 2];
}
bool solve3(double A[3][4]) {  // gaussian elimination with pivoting
  for (int c = 0; c < 3; ++c) {
    int p = c; for (int r = c + 1; r < 3; ++r) if (fabs(A[r][c]) > fabs(A[p][c])) p = r;
    if (fabs(A[p][c]) < 1e-9) return false;
    for (int k = 0; k < 4; ++k) { double t = A[c][k]; A[c][k] = A[p][k]; A[p][k] = t; }
    for (int r = 0; r < 3; ++r) if (r != c) { double f = A[r][c] / A[c][c]; for (int k = c; k < 4; ++k) A[r][k] -= f * A[c][k]; }
  }
  return true;
}
void calFinish() {
  float mLag[3], mRat[3];
  for (int p = 0; p < 3; ++p) { mLag[p] = median5(calLag[p]); mRat[p] = median5(calRat[p]); }
  double A[3][4] = {};
  int used = 0;
  for (int p = 0; p < 3; ++p) for (int k = 0; k < CAL_TAPS; ++k) {
    if (fabsf(calLag[p][k] - mLag[p]) > 2.5f || fabsf(calRat[p][k] - mRat[p]) > 0.3f) continue;  // outlier
    double f[3] = {1, calLag[p][k], calRat[p][k]};
    for (int i = 0; i < 3; ++i) { for (int j = 0; j < 3; ++j) A[i][j] += f[i] * f[j]; A[i][3] += f[i] * CAL_X[p]; }
    ++used;
  }
  Serial.printf("CAL medians: lag %.2f %.2f %.2f | ratio %.2f %.2f %.2f | used %d/15\n",
                mLag[0], mLag[1], mLag[2], mRat[0], mRat[1], mRat[2], used);
  if (used < 9 || !solve3(A)) { Serial.println("CAL THAT BAI: 3 diem khong phan biet duoc. Go dung diem, go vua phai, thu lai CAL"); return; }
  float c[3] = {(float)(A[0][3] / A[0][0]), (float)(A[1][3] / A[1][1]), (float)(A[2][3] / A[2][2])};
  float savedC[3]; memcpy(savedC, calC, sizeof c); bool savedOk = calibrated;
  memcpy(calC, c, sizeof c); calibrated = true;
  float err = 0; for (int p = 0; p < 3; ++p) err = fmaxf(err, fabsf(mapX(mLag[p], mRat[p]) - CAL_X[p]));
  if (err > 30 || (calC[1] * (mLag[2] - mLag[0]) * (CAL_X[2] - CAL_X[0]) < 0 && fabsf(mLag[2] - mLag[0]) > 1)) {
    memcpy(calC, savedC, sizeof c); calibrated = savedOk;
    Serial.printf("CAL THAT BAI: sai so %.0f px qua lon. Thu lai CAL\n", err); return;
  }
  calPrefs.putBytes("c", calC, sizeof calC);
  Serial.printf("CAL XONG: x = %.1f + %.2f*lag + %.1f*ratio  (sai so lon nhat %.0f px) da luu\n", calC[0], calC[1], calC[2], err);
}
void calTap(bool ok, float lag, float ratio, const char *why) {
  if (!ok) { Serial.printf("CAL tap bi loai (%s), go lai\n", why); return; }
  calLag[calPoint - 1][calN] = lag; calRat[calPoint - 1][calN] = ratio;
  calN = calN + 1;
  Serial.printf("CAL diem %d/3: %d/%d lag=%.2f ratio=%.2f\n", (int)calPoint, (int)calN, CAL_TAPS, lag, ratio);
  if (calN >= CAL_TAPS) {
    calN = 0;
    if (calPoint >= 3) { calPoint = 0; calFinish(); }
    else { calPoint = calPoint + 1; Serial.printf("CAL -> go %d lan o diem %d (x=%.0f)\n", CAL_TAPS, (int)calPoint, CAL_X[calPoint - 1]); }
  }
}

void feedTask(void *) {
  int16_t buf[128 * 2];
  float px = 0, py = 0, pz = 0;
  bool havePrev = false;
  uint32_t lastTap = 0, pendingAt = 0, deadline = 0;
  bool waiting = false;
  for (;;) {
    if (micOk && micEnabled) {
      size_t n = mic.readBytes((char *)buf, sizeof(buf)) / 4;
      for (size_t i = 0; i < n; ++i) {
        ringL[ringHead & (RING - 1)] = buf[i * 2];
        ringR[ringHead & (RING - 1)] = buf[i * 2 + 1];
        ringHead++;
      }
    } else vTaskDelay(2);
    uint32_t now = millis();
    if (waiting && (!micEnabled || (int32_t)(ringHead - deadline) >= 0)) {
      float lag = 0, ratio = 0; const char *why = "khong co mic";
      bool ok = micOk && micEnabled && tapFeatures(pendingAt, lag, ratio, why);
      waiting = false;
      if (calPoint) calTap(ok, lag, ratio, why);
      else {
        tapX = (micOk && micEnabled) ? (ok ? mapX(lag, ratio) : lastTapX) : random(30, 210);
        lastTapX = tapX; tapPending = true; tapCount++;
      }
    }
    float x, y, z;
    if (!imuOk || !imuRead(x, y, z)) continue;
    float jerk = fabsf(x - px) + fabsf(y - py) + fabsf(z - pz);
    bool flat = fabsf(z) > 0.7f;  // screen facing up (or down), not hand-held
    if (havePrev && flat && jerk > TAP_JERK_G && now - lastTap > 350 && !waiting) {
      lastTap = now; pendingAt = ringHead; deadline = ringHead + 500; waiting = true;
      if (micLog) Serial.printf("TAP imu jerk=%.2f\n", jerk);
    }
    px = x; py = y; pz = z; havePrev = true;
  }
}

void feedSetup() {
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  pinMode(PA_CTRL, OUTPUT); digitalWrite(PA_CTRL, LOW);
  imuOk = imuInit();
  for (int tries = 0; !imuOk && tries < 3; ++tries) { Serial.println("IMU no answer: freeing the I2C bus and trying again"); i2cUnstick(); delay(20); imuOk = imuInit(); }
  micOk = micInit();
  calPrefs.begin("feedcal");
  if (calPrefs.getBytesLength("c") == sizeof calC) { calPrefs.getBytes("c", calC, sizeof calC); calibrated = true; }
  Serial.printf("FEED_INIT imu=%d (0x%02X) mic=%d\n", imuOk, imuAddr, micOk);
  if (imuOk || micOk) xTaskCreatePinnedToCore(feedTask, "feed", 4096, nullptr, 2, &feedTaskHandle, 0);
}

void critterOnTap(float x);
void critterFoodAppeared(uint32_t now);
void dropFood(float x, int count = 3) {
  for (int k = 0; k < count; ++k)
    for (auto &f : food) if (!f.active) {
      f = {x + random(-7, 8), -(float)k * 6, 34 + random(0, 10), random(0, 628) / 100.0f, 0, true};
      break;
    }
}

bool foodNearest(float mx, float my, float &fx, float &fy) {
  float best = 1e9f; bool found = false;
  for (auto &f : food) {
    if (!f.active || f.y < 0) continue;
    float d = fabsf(f.x - mx) + fabsf(f.y - my) * 0.5f;
    if (d < best) { best = d; fx = f.x; fy = f.y; found = true; }
  }
  return found;
}
bool foodEat(float mx, float my, float rx, float ry) {
  for (auto &f : food)
    if (f.active && f.y >= 0 && fabsf(f.x - mx) < rx && fabsf(f.y - my) < ry) { f.active = false; return true; }
  return false;
}

// Called from updateSwimmers: steer toward nearest food.
bool hunting[3] = {};
void huntSwimmer(int i, Wander &m, uint32_t now, float baseSpeed) {
  hunting[i] = false;
  if (mainFull(i)) return;
  float cx = i < 2 ? m.x + (i == 0 ? 42 : 21) : m.x;
  float fx, fy;
  if (!foodNearest(cx, m.y, fx, fy)) return;
  hunting[i] = true;
  // Dead band: do not flip while food is near the body centre (avoids endless turning).
  if (fabsf(fx - cx) > 10) m.direction = fx >= cx ? 1 : -1;
  m.ty = fy - (i == 0 ? 8 : i == 1 ? 4 : 0);
  m.vx = baseSpeed * 2.4f;
  m.next = now + 250;
}
void huntCrab(uint32_t now) {
  if (mainFull(3)) return;
  float fx, fy;
  if (!foodNearest(crabX + 18, crabY, fx, fy) || fy < FOOD_FLOOR - 40) return;
  crabDirection = fx >= crabX + 18 ? 1 : -1;
  crabSpeed = 40;
  nextCrabChoice = now + 250;
}
bool eatMain(int i, float mx, float my, float rx, float ry) {
  if (mainFull(i) || !foodEat(mx, my, rx, ry)) return false;
  mainFed[i]++; mainFedAt[i] = millis(); mainAteAt[i] = mainFedAt[i] | 1; spawnHeart(mx, my - 4);
  return true;
}
void feedEatMain() {
  for (int i = 0; i < 3; ++i) {
    if (!fishInTank(i)) continue;
    Wander &m = swimmers[i];
    // Mouth zone = whole front half of the body, so food under the head is always eaten.
    int bw = i == 0 ? 84 : 42;
    float mx = i == 2 ? m.x : m.x + bw * (m.direction > 0 ? 0.75f : 0.25f);
    float rx = i == 2 ? 14 : bw * 0.25f + 10;
    float my = i == 0 ? m.y + 8 : i == 1 ? m.y + 4 : m.y;
    eatMain(i, mx, my, rx, i == 0 ? 18 : 14);
  }
  if (fishInTank(3)) eatMain(3, crabX + 18, crabY + 6, 16, 30);
}

void feedTick(float dt, float t) {
  uint32_t ms = millis();
  for (int i = 0; i < 4; ++i) if (mainFed[i] && ms - mainFedAt[i] > HUNGER_RESET_MS) mainFed[i] = 0;
  for (auto &h : hearts) if (h.active) {
    h.age += dt; h.y -= 16 * dt; h.x += sinf(h.age * 4) * 5 * dt;
    if (h.age > 2.2f || h.y < -6) h.active = false;
  }
  { static bool hadFood = false; bool any = false; for (auto &f : food) if (f.active) { any = true; break; }
    if (any && !hadFood) critterFoodAppeared(ms);
    hadFood = any; }
  if (tapPending) { tapPending = false; critterOnTap(tapX); dropFood(tapX); }
  for (auto &f : food) {
    if (!f.active) continue;
    if (f.y < FOOD_FLOOR) { f.y += f.vy * dt; f.x += sinf(t * 2 + f.phase) * 4 * dt; }
    else { f.y = FOOD_FLOOR; f.rest += dt; if (f.rest * 1000 > FOOD_LIFE_MS) f.active = false; }
  }
}
void drawHearts() {
  static const uint8_t shape[4] = {0b01010, 0b11111, 0b01110, 0b00100};
  for (auto &h : hearts) {
    if (!h.active) continue;
    uint16_t c = h.age < 1.5f ? rgb(255, 105, 150) : rgb(150, 70, 95);
    for (int r = 0; r < 4; ++r) for (int k = 0; k < 5; ++k)
      if (shape[r] & (16 >> k)) canvas.drawPixel((int)h.x - 2 + k, (int)h.y + r, c);
  }
}
void drawCalOverlay() {
  if (!calPoint) return;
  int x = (int)CAL_X[calPoint - 1];
  for (int y = 0; y < H; y += 6) canvas.drawFastVLine(x, y, 3, rgb(255, 220, 80));
  canvas.setTextSize(1); canvas.setTextColor(rgb(255, 220, 80));
  canvas.setCursor(x < 60 ? 4 : x > 180 ? 130 : 70, 6);
  canvas.printf("CAL %d/3  go %d/%d", (int)calPoint, (int)calN, CAL_TAPS);
}
void drawFood() {
  drawCalOverlay();
  drawHearts();
  for (auto &f : food)
    if (f.active && f.y >= 0) canvas.fillRect((int)f.x, (int)f.y, 2, 2, f.rest > 3 ? rgb(110, 85, 50) : rgb(225, 175, 90));
}

// Serial: TAP (fake tap), MICLOG, MICFLIP, JERK=0.3, LAGPX=10, RATIOPX=70
bool magCommand(const String &c);   // CompassBus.h
bool feedCommand(const String &c) {
  if (c == "TAP") { dropFood(random(30, 210)); return true; }
  if (c == "GAME") { if (appModeIsGame()) gameStop(); else gameStart(); return true; }
  if (c.startsWith("STICK ")) { float e = 0, r = 0; if (sscanf(c.c_str() + 6, "%f %f", &e, &r) == 2 && e >= 1 && e <= 3 && r >= 4 && r <= 40) setGameStick(e, r); return true; }
  if (c.startsWith("PITCH ")) { float m = 0, f = 0; if (sscanf(c.c_str() + 6, "%f %f", &m, &f) == 2 && m >= 20 && m <= 70 && f > 15) setGamePitch(m, f); return true; }
  if (c.startsWith("DEAD ")) { float a = 0, b = 0; if (sscanf(c.c_str() + 5, "%f %f", &a, &b) == 2 && a >= 0 && b > a + 5) setGameDead(a, b); return true; }
  if (c == "GSTAT") { gamePrintStat(); return true; }
  if (magCommand(c)) return true;
  if (c == "LOG") { statusLog = !statusLog; Serial.printf("statusLog=%d\n", statusLog); return true; }
  if (c == "CAL") {
    calN = 0; calPoint = 1;
    Serial.printf("CAL bat dau: dat board nam ngua, go %d lan vao mep TRAI (vach tren man hinh), roi giua, roi PHAI\n", CAL_TAPS);
    return true;
  }
  if (c == "CALSTOP") { calPoint = 0; Serial.println("CAL huy"); return true; }
  if (c == "CALRESET") { calibrated = false; calPrefs.remove("c"); Serial.println("CAL xoa, dung gia tri mac dinh"); return true; }
  if (c == "CALSHOW") { Serial.printf("calibrated=%d x = %.1f + %.2f*lag + %.1f*ratio\n", calibrated, calC[0], calC[1], calC[2]); return true; }
  if (c == "MICLOG") { micLog = !micLog; Serial.printf("micLog=%d\n", micLog); return true; }
  if (c == "MICFLIP") { MIC_SIGN = -MIC_SIGN; Serial.printf("MIC_SIGN=%d\n", MIC_SIGN); return true; }
  if (c.startsWith("JERK=")) { TAP_JERK_G = c.substring(5).toFloat(); return true; }
  if (c.startsWith("LAGPX=")) { LAG_PX = c.substring(6).toFloat(); return true; }
  if (c.startsWith("RATIOPX=")) { RATIO_PX = c.substring(8).toFloat(); return true; }
  return false;
}

// ---- ASCII body that turns section by section ----
// face: -1 (left) .. +1 (right), head: target heading. Chars flip form one at a time from the
// old head end towards the tail ('|' while flipping) and the body narrows while it rotates.
// Size pulse after eating: jumps to 1.5x then eases back to 1x over 1 s.
constexpr uint32_t GROW_MS = 1000;
float growFactor(uint32_t eatenAt, uint32_t now) {
  uint32_t age = now - eatenAt;
  if (!eatenAt || age >= GROW_MS) return 1;
  float k = 1 - age / (float)GROW_MS;
  return 1 + 0.5f * k * k;
}
GFXcanvas1 glyphCanvas(8, 8);
// Glyph at fractional scale (Adafruit text size is integer only): render 5x7 at size 1, then blit scaled.
void drawGlyphScaled(char ch, float x, float y, float s, uint16_t col) {
  glyphCanvas.fillScreen(0);
  glyphCanvas.setTextSize(1); glyphCanvas.setTextColor(1);
  glyphCanvas.setCursor(0, 0); glyphCanvas.write(ch);
  for (int gy = 0; gy < 7; ++gy) for (int gx = 0; gx < 5; ++gx) {
    if (!glyphCanvas.getPixel(gx, gy)) continue;
    int x0 = (int)roundf(x + gx * s), x1 = (int)roundf(x + (gx + 1) * s);
    int y0 = (int)roundf(y + gy * s), y1 = (int)roundf(y + (gy + 1) * s);
    canvas.fillRect(x0, y0, max(1, x1 - x0), max(1, y1 - y0), col);
  }
}
void drawTurningBody(const char *R, const char *L, int n, float cx, float y, int scale, float face, int head,
                     float ph, float sp, float a0, float a1, float pitch, uint16_t col, int finTail, float grow = 1) {
  float u = (face + 1) * 0.5f, sq = 0.4f + 0.6f * fabsf(face), step = 6.0f * scale * grow;
  if (grow > 1.001f) { y -= (grow - 1) * 3.5f * scale; a0 *= grow; a1 *= grow; }
  canvas.setTextSize(scale);
  for (int i = 0; i < n; ++i) {
    float k = u * n - (i + 0.5f);
    char ch = k >= 0.5f ? R[i] : (k <= -0.5f ? L[i] : '|');
    int fromHead = head > 0 ? n - 1 - i : i;
    float wave = sinf(ph - fromHead * sp) * (a0 + fromHead * a1);
    float lean = fmaxf(-4, fminf(4, pitch * fromHead));
    uint16_t ink = ch == 'o' || ch == 'O' ? EYE_INK : (fromHead >= n - finTail && finTail ? FIN_INK : col);
    canvas.setTextColor(ink);
    float px = cx + (i - (n - 1) * 0.5f) * step * sq - step * 0.5f * sq;
    if (grow > 1.001f) drawGlyphScaled(ch, px, y + wave + lean, scale * grow, ink);
    else { canvas.setCursor((int)px, (int)(y + wave + lean)); canvas.write(ch); }
  }
}

// ---- Extra species (ambient; not transferable to phone). Swimmers steer by velocity;
// schools (grp>0) use cohesion + alignment + separation so members swim together. ----
enum Kind : uint8_t { MINNOW, ANGEL, PUFFER, EEL, HORSE, JELLY, STAR };
struct Critter {
  Kind kind; float x, y, vx, ty, phase; int8_t dir; uint32_t next; uint16_t color;
  uint8_t grp = 0; float bx = 0, by = 0, face = 1, sp = 0; int8_t head = 1; uint8_t fed = 0; uint32_t fedAt = 0, ateAt = 0; bool on = false, leaving = false, entering = false;
  uint32_t huntAfter = 0, startleUntil = 0, curiousUntil = 0, puffAt = 0; float tapFrom = 0;
};
#define MINN rgb(240, 180, 120)
Critter critters[40] = {
  {MINNOW, 30, 60, 20, 60, 0.0f, 1, 0, MINN, 1},
  {MINNOW, 12, 72, 20, 70, 0.4f, 1, 0, MINN, 1},
  {MINNOW, 18, 50, 20, 80, 0.8f, 1, 0, MINN, 1},
  {MINNOW, 4, 66, 20, 64, 1.2f, 1, 0, MINN, 1},
  {MINNOW, 36, 80, 20, 64, 1.6f, 1, 0, MINN, 1},
  {MINNOW, 8, 88, 20, 64, 2.0f, 1, 0, MINN, 1},
  {ANGEL, 150, 110, 13, 110, 2.0f, -1, 0, rgb(240, 225, 140), 2},
  {ANGEL, 176, 122, 13, 110, 3.0f, -1, 0, rgb(180, 230, 150), 2},
  {PUFFER, 170, 140, 9, 140, 1.0f, -1, 0, rgb(235, 200, 110)},
  {EEL, 20, 180, 14, 180, 0.5f, 1, 0, rgb(150, 190, 120)},
  {HORSE, 205, 150, 0, 150, 0.0f, 1, 0, rgb(240, 150, 170)},
  {JELLY, 80, 100, 0, 100, 0.0f, 1, 0, rgb(200, 150, 235)},
  {JELLY, 190, 60, 0, 60, 2.0f, 1, 0, rgb(160, 190, 240)},
  {STAR, 100, 222, 0, 222, 0.0f, 1, 0, rgb(240, 120, 90)},
  {STAR, 205, 224, 0, 224, 1.0f, 1, 0, rgb(240, 160, 90)},
};
constexpr int CRITTERS = sizeof(critters) / sizeof(critters[0]);
const char *critterBody(Kind k, int dir) {
  switch (k) {
    case MINNOW: return dir > 0 ? "><o>" : "<o><";
    case ANGEL:  return dir > 0 ? "(|o>" : "<o|)";
    case PUFFER: return dir > 0 ? "{oO}>" : "<{Oo}";
    case EEL:    return dir > 0 ? "~~~~~~o>" : "<o~~~~~~";
    default:     return "";
  }
}
int critterWidth(const Critter &c) { return c.kind <= EEL ? (int)strlen(critterBody(c.kind, 1)) * 6 : 18; }
uint8_t critterMax(Kind k) { return k == MINNOW ? 1 : k == ANGEL ? 2 : k == PUFFER ? 3 : k == EEL ? 3 : k == HORSE ? 2 : k == JELLY ? 2 : 2; }
// Vertical push away from nearby critters, for the main swimmers.
float critterPushY(float cx, float cy) {
  float push = 0;
  for (auto &o : critters) {
    if (!o.on) continue;
    float dx = cx - (o.x + critterWidth(o) * 0.5f), dy = cy - o.y;
    float d = fabsf(dx) * 0.6f + fabsf(dy);
    if (d < 55) push += (dy >= 0 ? 1 : -1) * (55 - d) * 0.5f;
  }
  return push;
}
// ---- Personality: preferred depth band, reaction delay to food (shy = slow), reaction to a tap ----
void depthBand(Kind k, int &lo, int &hi) {
  switch (k) {
    case MINNOW: lo = 34; hi = 110; break;   // upper water, curious
    case ANGEL:  lo = 70; hi = 150; break;   // mid water, curious
    case PUFFER: lo = 110; hi = 185; break;  // lower, shy, puffs up
    case EEL:    lo = 165; hi = 212; break;  // near the floor, shy
    default:     lo = 40; hi = 190;
  }
}
uint32_t reactDelayMs(Kind k) { return k == PUFFER ? 1200 : k == EEL ? 1800 : 0; }
float puffScale(const Critter &c, uint32_t now) {  // pufferfish inflate: quick ramp up, hold, ease back
  if (c.kind != PUFFER || !c.puffAt) return 1;
  uint32_t age = now - c.puffAt;
  if (age >= 2600) return 1;
  if (age < 200) return 1 + 0.7f * age / 200.0f;
  if (age < 2000) return 1.7f;
  float k = 1 - (age - 2000) / 600.0f; return 1 + 0.7f * k * k;
}
void critterOnTap(float x) {
  uint32_t now = millis();
  for (auto &c : critters) {
    if (!c.on) continue;
    float d = fabsf(c.x + critterWidth(c) * 0.5f - x);
    c.tapFrom = x;
    if (c.kind == MINNOW || c.kind == ANGEL) c.curiousUntil = now + 4000;
    else if ((c.kind == PUFFER || c.kind == EEL) && d < 120) {
      c.startleUntil = now + 1200;
      if (c.kind == PUFFER) c.puffAt = now;
    }
  }
}
void critterFoodAppeared(uint32_t now) {
  for (auto &c : critters) c.huntAfter = now + reactDelayMs(c.kind) + random(0, 400);
}
const char *KIND_IDS[7] = {"minnow", "angel", "puffer", "eel", "horse", "jelly", "star"};
constexpr int KIND_MAX_PER = 8;
int speciesIndex(const String &id) { for (int k = 0; k < 7; ++k) if (id == KIND_IDS[k]) return k; return -1; }
constexpr float EXIT_SPEED = 30;  // px/s while crossing the edge
struct PendingSpawn { uint8_t kind; uint32_t at; bool used; };
PendingSpawn pend[8] = {};
int pendingCount(Kind k) { int n = 0; for (auto &p : pend) if (p.used && p.kind == k) ++n; return n; }
int critterCount(Kind k) { int n = 0; for (auto &c : critters) if (c.on && !c.leaving && c.kind == k) ++n; return n; }
void saveCounts() { uint8_t b[7]; for (int k = 0; k < 7; ++k) b[k] = critterCount((Kind)k); preferences.putBytes("tcnt", b, 7); }
String speciesJson() {
  String r = "[";
  for (int k = 0; k < 7; ++k) { if (k) r += ','; r += "{\"id\":\"" + String(KIND_IDS[k]) + "\",\"tank\":" + String(critterCount((Kind)k)) + "}"; }
  return r + "]";
}
Critter *spawnCritter(Kind k, bool fromEdge) {
  static const uint16_t cols[7] = {rgb(240, 180, 120), rgb(240, 225, 140), rgb(235, 200, 110), rgb(150, 190, 120),
                                   rgb(240, 150, 170), rgb(200, 150, 235), rgb(240, 120, 90)};
  for (auto &c : critters) if (!c.on) {
    c = Critter();
    c.kind = k; c.on = true; c.entering = fromEdge; c.phase = random(0, 628) / 100.0f;
    c.grp = k == MINNOW ? 1 : k == ANGEL ? 2 : 0;
    c.color = (k == ANGEL && random(0, 2)) ? rgb(180, 230, 150) : cols[k];
    c.dir = fromEdge ? -1 : (random(0, 2) ? 1 : -1);
    c.x = fromEdge ? W + 6 : random(20, 200);
    c.y = k == STAR ? 222 : random(40, 180); c.ty = c.y;
    c.vx = k <= EEL ? sizeSpeed(critterWidth(c)) : 0;
    c.head = c.dir; c.face = c.dir; c.bx = c.dir * c.vx;
    return &c;
  }
  return nullptr;
}
// 0 ok, 1 none to give, 2 tank full, 3 duplicate (already applied)
uint32_t lastCrossMs = 0;
int critterTransfer(int kind, bool toPhone, const String &op, uint32_t delayMs) {
  static char seen[8][64]; static uint8_t head = 0;
  lastCrossMs = 0;
  for (auto &s : seen) if (!strcmp(s, op.c_str())) return 3;
  if (toPhone) {
    int best = -1; float bx = -1e9f;
    for (int i = 0; i < 40; ++i) if (critters[i].on && !critters[i].leaving && critters[i].kind == kind && critters[i].x > bx) { bx = critters[i].x; best = i; }
    if (best < 0) return 1;
    Critter &c = critters[best]; c.leaving = true; c.entering = false;
    lastCrossMs = (uint32_t)(fmaxf(0, W + 6 - c.x) / EXIT_SPEED * 1000);  // time until it is off screen
  } else {
    if (critterCount((Kind)kind) + pendingCount((Kind)kind) >= KIND_MAX_PER) return 2;
    PendingSpawn *slot = nullptr; for (auto &p : pend) if (!p.used) { slot = &p; break; }
    if (!slot) return 2;
    *slot = {(uint8_t)kind, millis() + min(delayMs, (uint32_t)10000), true};
  }
  strncpy(seen[head], op.c_str(), 63); seen[head][63] = 0; head = (head + 1) & 7;
  saveCounts();
  return 0;
}
void critterInit() {
  uint8_t b[7];
  if (preferences.getBytesLength("tcnt") == 7) {
    preferences.getBytes("tcnt", b, 7);
    for (auto &c : critters) c.on = false;
    for (int k = 0; k < 7; ++k) for (int n = 0; n < b[k] && n < KIND_MAX_PER; ++n) spawnCritter((Kind)k, false);
  } else {
    for (int i = 0; i < 15; ++i) {
      Critter &c = critters[i]; c.on = true;
      if (c.kind <= EEL) c.vx = sizeSpeed(critterWidth(c));
      c.head = c.dir; c.face = c.dir; c.bx = c.dir * c.vx;
    }
    saveCounts();
  }
}

void swimUpdate(int idx, float dt, uint32_t now) {
  Critter &c = critters[idx];
  int w = critterWidth(c);
  float cx = c.x + w * 0.5f, dx, dy, fx, fy;
  bool leader = c.grp && [&] { for (int j = 0; j < CRITTERS; ++j) if (critters[j].on && critters[j].grp == c.grp) return j == idx; return false; }();
  bool hunting = c.kind <= EEL && c.fed < critterMax(c.kind) && now >= c.startleUntil && now >= c.huntAfter && foodNearest(cx, c.y, fx, fy);
  if (hunting) {
    dx = (fx >= cx ? 1 : -1) * sizeSpeed(w) * 2.4f; dy = fmaxf(-34, fminf(34, (fy - 3 - c.y) * 2));
    float ex = c.x + (c.bx > 0 ? w : 0);
    if (foodEat(ex, c.y + 3, 10, 12)) { c.fed++; c.fedAt = millis(); c.ateAt = c.fedAt | 1; spawnHeart(ex, c.y - 3); c.next = 0; }
  } else {
    if (!c.grp || leader) {
      if (!c.next || (int32_t)(now - c.next) >= 0) {
        if (c.next && random(0, 3) == 0) c.dir = -c.dir;
        float base = sizeSpeed(w);
        c.vx = fmaxf(base * 0.75f, fminf(base * 1.2f, c.vx * (0.8f + random(0, 40) / 100.0f)));
        int lo, hi; depthBand(c.kind, lo, hi); c.ty = random(lo, hi);
        c.next = now + random(3000, 8000);
      }
      if (c.grp) { if (c.x < 24) c.dir = 1; if (c.x + w > W - 24) c.dir = -1; }
    }
    dx = c.dir * c.vx; dy = fmaxf(-14, fminf(14, (c.ty - c.y) * 0.8f));
    if (now < c.startleUntil) { dx = (cx >= c.tapFrom ? 1 : -1) * sizeSpeed(w) * 2.2f; dy = (c.ty - c.y) * 0.3f; }
    else if (now < c.curiousUntil) { dx = (c.tapFrom >= cx ? 1 : -1) * sizeSpeed(w) * 1.4f; }
  }
  if (!hunting) {
    // Keep away from other schools / species and the big swimmers while there is room elsewhere.
    float rx = 0, ry = 0;
    for (int j = 0; j < CRITTERS; ++j) {
      Critter &o = critters[j];
      if (!o.on || j == idx || (c.grp && o.grp == c.grp)) continue;
      float ddx = cx - (o.x + critterWidth(o) * 0.5f), ddy = c.y - o.y, d = fabsf(ddx) * 0.6f + fabsf(ddy);
      if (d < 50) { float k = (50 - d) / 50 * 38; rx += (ddx >= 0 ? 1 : -1) * k * 0.6f; ry += (ddy >= 0 ? 1 : -1) * k; }
    }
    for (int j = 0; j < 3; ++j) {
      if (!fishInTank(j)) continue;
      float ox = swimmers[j].x + (j == 0 ? 42 : j == 1 ? 21 : 0), oy = swimmers[j].y + (j < 2 ? 8 : 0);
      float ddx = cx - ox, ddy = c.y - oy, d = fabsf(ddx) * 0.5f + fabsf(ddy);
      if (d < 60) { float k = (60 - d) / 60 * 38; rx += (ddx >= 0 ? 1 : -1) * k * 0.6f; ry += (ddy >= 0 ? 1 : -1) * k; }
    }
    dx += rx; dy += ry;
  }
  if (c.grp) {
    float sx = 0, sy = 0, vxs = 0, vys = 0, px = 0, py = 0; int n = 0;
    for (int j = 0; j < CRITTERS; ++j) {
      Critter &o = critters[j];
      if (!o.on || j == idx || o.grp != c.grp) continue;
      float ox = o.x + critterWidth(o) * 0.5f, ddx = cx - ox, ddy = c.y - o.y;
      px += ox; py += o.y; vxs += o.bx; vys += o.by; ++n;
      float d = fabsf(ddx) * 0.5f + fabsf(ddy);
      if (d < 28) { float k = (28 - d) / 28 * 40; sx += (ddx >= 0 ? 1 : -1) * k * 0.6f; sy += (ddy >= 0 ? 1 : -1) * k; }
    }
    if (n) {
      px /= n; py /= n; vxs /= n; vys /= n;
      if (!leader) {  // follow the school's heading at full cruise speed (the old 0.7 factor slowed the whole school each step)
        float v = sqrtf(vxs * vxs + vys * vys), cruise = sizeSpeed(w);
        float k = v > 1 ? fmaxf(1.0f, cruise / v) : 1.0f;
        dx = vxs * k; dy = vys * k * 0.5f;
      }
      float coh = leader ? 0.2f : 0.55f;
      dx += fmaxf(-28, fminf(28, (px - cx) * coh)) + sx;
      dy += fmaxf(-20, fminf(20, (py - c.y) * coh)) + sy;
    }
    if (c.x < 12) dx += 40; if (c.x + w > W - 12) dx -= 40;
    if (c.y < 28) dy += 25; if (c.y > 188) dy -= 25;
  }
  float blend = 1 - expf(-dt * 1.8f);
  c.bx += (dx - c.bx) * blend; c.by += (dy - c.by) * blend;
  c.x += c.bx * dt; c.y += c.by * dt;
  if (!c.grp) {
    if (c.bx > 0 && c.x > W + 6) c.x = -w - 6;
    if (c.bx < 0 && c.x < -w - 6) c.x = W + 6;
  }
  if (c.bx > 5) c.head = 1; else if (c.bx < -5) c.head = -1;
  float turn = 3.2f * dt;
  c.face += fmaxf(-turn, fminf(turn, c.head - c.face));
  c.sp += dt * (3.5f + sqrtf(c.bx * c.bx + c.by * c.by) * 0.12f);
}

void critterUpdate(float dt, uint32_t now, float t) {
  for (auto &p : pend) if (p.used && (int32_t)(now - p.at) >= 0) { p.used = false; if (spawnCritter((Kind)p.kind, true)) saveCounts(); }
  for (auto &c : critters) if (c.fed && now - c.fedAt > HUNGER_RESET_MS) c.fed = 0;
  for (int i = 0; i < CRITTERS; ++i) {
    Critter &c = critters[i];
    if (!c.on) continue;
    if (c.leaving || c.entering) {  // swims straight across the edge, no hunting or avoidance
      int w = critterWidth(c);
      c.dir = c.leaving ? 1 : -1; c.head = c.dir; c.bx = c.dir * EXIT_SPEED; c.by = 0;
      c.x += c.bx * dt;
      c.face += fmaxf(-3.2f * dt, fminf(3.2f * dt, c.head - c.face));
      c.sp += c.kind == STAR ? c.dir * EXIT_SPEED * dt * 0.35f : dt * (3.5f + EXIT_SPEED * 0.12f);
      if (c.leaving && c.x > W + 6) { c.on = false; c.leaving = false; }
      else if (c.entering && c.x <= W - w - 24) { c.entering = false; c.bx = c.dir * c.vx; }
      continue;
    }
    if (c.kind <= EEL) swimUpdate(i, dt, now);
    else {
      // Slow creatures: drift towards food, eat what touches them.
      float fx, fy, cx = c.x + 9, cy = c.y + (c.kind == STAR ? 0 : 8);
      if (c.fed < critterMax(c.kind) && foodNearest(cx, cy, fx, fy)) {
        if (c.kind != STAR) { c.x += fmaxf(-18, fminf(18, fx - cx)) * dt * 1.5f; c.y += fmaxf(-18, fminf(18, fy - cy)) * dt * 1.5f; }
        if (foodEat(cx, cy, 14, c.kind == STAR ? 20 : 14)) { c.fed++; c.fedAt = now; c.ateAt = now | 1; spawnHeart(cx, c.y - 4); }
      }
      if (c.kind == STAR) {  // crawl slowly along the floor, body turns with the distance travelled
        if (!c.next || (int32_t)(now - c.next) >= 0) {
          if (c.next && random(0, 3) == 0) c.dir = -c.dir;
          c.vx = random(0, 4) ? random(4, 9) : 0;  // sometimes rest
          c.next = now + random(3000, 9000);
        }
        float nx = c.x + c.dir * c.vx * dt;
        if (nx < 4 || nx > W - 24) c.dir = -c.dir;
        else {
          bool blocked = false;
          for (auto &o : critters) if (&o != &c && o.on && o.kind == STAR && fabsf(o.x - nx) < 20) blocked = true;
          if (blocked) c.dir = -c.dir; else { c.x = nx; c.sp += c.dir * c.vx * dt * 0.35f; }
        }
        continue;
      }
    }
    if (c.kind == JELLY) {
      c.y += sinf(t * 0.8f + c.phase) * 8 * dt; c.x += sinf(t * 0.3f + c.phase * 2) * 6 * dt;
      c.y = fmaxf(20, fminf(190, c.y));
    } else if (c.kind == HORSE) {
      float ty = 110 + sinf(t * 0.4f + c.phase) * 35;
      c.y += fmaxf(-14, fminf(14, (ty - c.y) * 0.8f)) * dt; c.x += sinf(t * 0.25f) * 3 * dt;
    }
    c.x = fmaxf(0, fminf(W - 20, c.x)); c.y = fmaxf(10, fminf(200, c.y));
  }
}
void critterDraw(float t) {
  canvas.setTextSize(1);
  for (auto &c : critters) {
    if (!c.on) continue;
    int x = (int)c.x, y = (int)c.y;
    if (c.kind <= EEL) {
      int n = strlen(critterBody(c.kind, 1));
      bool eel = c.kind == EEL;
      float spd = fminf(1.6f, 0.6f + sqrtf(c.bx * c.bx + c.by * c.by) / 30);
      drawTurningBody(critterBody(c.kind, 1), critterBody(c.kind, -1), n, c.x + n * 3.0f, c.y, 1, c.face, c.head,
                      c.sp + c.phase, eel ? 0.9f : 0.8f, (eel ? 0.8f : 0.3f) * spd, (eel ? 0.45f : 0.25f) * spd,
                      -c.by * 0.02f * c.head, c.color, 0, fmaxf(growFactor(c.ateAt, millis()), puffScale(c, millis())));
    } else {
      float g = growFactor(c.ateAt, millis());
      if (c.kind == HORSE) {
        float ax = x + 5, ay = y + 21;  // scale about the tail tip
        auto X = [&](float v) { return (int)roundf(ax + (v - ax) * g); };
        auto Y = [&](float v) { return (int)roundf(ay + (v - ay) * g); };
        drawGlyphScaled('S', X(x), Y(y), 2 * g, c.color);
        drawGlyphScaled('\'', X(x + 9), Y(y + 1), g, EYE_INK);
        canvas.drawLine(X(x + 2), Y(y + 16), X(x - 2 + (int)(sinf(t * 3) * 2)), Y(y + 21), c.color);
      } else if (c.kind == JELLY) {
        float ax = x + 15, ay = y;  // scale about the top centre
        auto X = [&](float v) { return (int)roundf(ax + (v - ax) * g); };
        auto Y = [&](float v) { return (int)roundf(ay + (v - ay) * g); };
        const char *cap = "(^^^)";
        for (int k = 0; k < 5; ++k) drawGlyphScaled(cap[k], X(x + k * 6), Y(y), g, c.color);
        for (int k = 0; k < 4; ++k) {
          int px = X(x + 3 + k * 6), py = Y(y + 8);
          for (int s2 = 1; s2 <= 4; ++s2) {
            int nx = X(x + 3 + k * 6 + (int)(sinf(t * 2.5f - s2 * 0.8f + k) * s2 * 0.8f)), ny = Y(y + 8 + s2 * 3);
            canvas.drawLine(px, py, nx, ny, c.color); px = nx; py = ny;
          }
        }
      } else {
        float yy = y - 8 + (sinf(t * 1.2f + c.phase) > 0.9f ? 1 : 0);
        static const char SPIN[4] = {'*', 'x', '+', 'X'};
        drawGlyphScaled(SPIN[((int)floorf(c.sp) % 4 + 4) % 4], x - 6 - (g - 1) * 5, yy - (g - 1) * 14, 2 * g, c.color);
      }
    }
  }
}
