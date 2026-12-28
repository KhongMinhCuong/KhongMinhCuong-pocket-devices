#pragma once
// The magnetometer on the I2C bus (shared with the IMU, mic ADC and speaker codec), its calibration and its Serial commands.
// Included from GameLink.h after Feed.h (which owns the Wire bus and i2cRead / i2cWrite) and before gameTask.
//   Serial:  I2CSCAN        list every device on the bus
//            MAGINFO        which chip was found, strength, quality of the saved calibration, how many samples the fusion accepted / rejected
//            MAGCAL         start collecting: turn the board slowly through ALL directions for ~25 s; MAGCAL again (or MAGDONE) to finish and save
//            MAGAXIS        measure the mounting sign: turn the board about its vertical axis, then it is stored
//            MAGOFF / MAGON switch the yaw correction off / on
#include <Preferences.h>
#include "Compass.h"
#include "Control9.h"
// module axes -> board axes (x forward, y left, z up). The calibration is kept in the MODULE's own axes; this map is applied after it, so it can be changed any time without a new MAGCAL.
// magMapIdx 0..7 = the 8 ways the module can be mounted: bits 0-1 = turned by 0 / 90 / 180 / 270 deg about the vertical, bit 2 = upside down (component side down). Find the right one with BOOT taps in the Compass test app (or MAGMAP n).
volatile uint8_t magMapIdx = 0; int magAxisIdx = 48;   // 48 = the built-in module -> board -> IMU mapping; 0..47 = a fixed rotation chosen with MAGAXES (set by hand, never learned while flying)
fl::V3 magLastMod, magLastImu, magLastBuiltIn;   // last accepted sample: calibrated field in the MODULE's axes / in the IMU's axes (MAGREC)
struct MagRec { volatile bool on = false, finished = false; float t = 0; int dropStr = 0, dropAcc = 0, dropSpin = 0; fl::AxisFit fit; } magRec;
fl::Ahrs9 ahrs9;   // the attitude filter (Control9.h); global so MAGINFO and the game screen can read its compass statistics
mag::V magMap(mag::V v) { bool f = magMapIdx & 4; float x = v.x, y = ((magMapIdx & 8) ? -v.y : v.y) * (f ? -1 : 1), z = f ? -v.z : v.z;   // bit3 = mirror (the chip's axes are left-handed against the board's: the needle then runs the wrong way round)
  switch (magMapIdx & 3) { case 1: return {-y, x, z}; case 2: return {-x, -y, z}; case 3: return {y, -x, z}; default: return {x, y, z}; } }
// HMC5883L gain codes (config B bits 7..5): 0 = +-0.88 G 1370 LSB/G, 1 = +-1.3 G 1090, 2 = +-1.9 G 820, 3 = +-2.5 G 660, 4 = +-4.0 G 440, 5 = +-4.7 G 390, 6 = +-5.6 G 330, 7 = +-8.1 G 230.
// Code 3 (+-2.5 gauss = 250 uT) leaves room for Earth's 50 uT plus a fixed magnet offset of up to ~200 uT; use code 5 or 7 (0xA0 / 0xE0) if MAGINFO reports saturation near the speaker.
static const float HMC_LSB_PER_GAUSS = 660.0f; volatile bool magSaturated = false; volatile uint32_t magReads = 0, magNoNew = 0, magRepeat = 0, magFail = 0;   // reads tried / chip had no new sample / same numbers as the read before / bus error: MAGINFO prints them
enum MagChip : uint8_t { MAG_NONE = 0, MAG_HMC = 1, MAG_QMC = 2, MAG_QMCP = 3 };   // QMCP = QMC5883P (newer chip, address 0x2C, sold as GY-271 / GY-273 too)
volatile uint8_t magChip = MAG_NONE; bool magEnabled = true, magCalibrating = false; mag::Cal magCal; mag::Collector magCol; mag::Fusion magFus;
volatile float magStrengthNow = 0, magHeadingNow = 0; volatile bool magFresh = false; bool magAxisRunning = false; float magAxisH0 = 0, magAxisYaw = 0;
extern volatile bool soundActive;   // true while the speaker plays (Speaker.h); the fusion ignores the field then

void i2cScan() {
  Serial.println("I2C scan:"); int found = 0;
  for (uint8_t a = 1; a < 127; ++a) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) { ++found;
      const char *nm = a == 0x1E ? "  <- HMC5883L magnetometer" : a == 0x0D ? "  <- QMC5883L magnetometer" : a == 0x2C ? "  <- maybe QMC5883P magnetometer (run MAGPROBE)" : (a == 0x6B || a == 0x6A) ? "  <- QMI8658 IMU" : a == 0x40 ? "  <- ES7210 mic ADC" : a == 0x18 ? "  <- ES8311 speaker codec" : "";
      Serial.printf("  0x%02X%s\n", a, nm); } }
  Serial.printf("%d device(s)\n", found);
}
bool magInit() {
  magChip = MAG_NONE;
  Wire.beginTransmission(0x1E); bool hmc = Wire.endTransmission() == 0; Wire.beginTransmission(0x0D); bool qmc = Wire.endTransmission() == 0;
  { uint8_t id = 0; Wire.beginTransmission(0x2C); bool p = Wire.endTransmission() == 0; if (p && i2cRead(0x2C, 0x00, &id, 1) && id == 0x80) {   // QMC5883P: chip id register 0x00 reads 0x80; only then is it treated as a magnetometer
      i2cWrite(0x2C, 0x0B, 0x08); i2cWrite(0x2C, 0x0A, 0xCF); magChip = MAG_QMCP; Serial.println("MAG QMC5883P found at 0x2C (range +-8 gauss, continuous)"); return true; } }
  if (qmc) {   // QMC5883L: 0x0B = period 1, 0x09 = control 1: continuous, 50 Hz, +-2 gauss, 512 oversampling
    uint8_t id = 0; i2cRead(0x0D, 0x0D, &id, 1); i2cWrite(0x0D, 0x0B, 0x01); i2cWrite(0x0D, 0x09, 0x1D); magChip = MAG_QMC; Serial.printf("MAG QMC5883L found (chip id 0x%02X)\n", id); return true; }
  if (hmc) {   // HMC5883L: config A (0x00): 8 samples averaged, 75 Hz; config B (0x01): gain code 3 = +-2.5 gauss, 660 LSB/gauss (see HMC_LSB_PER_GAUSS); mode (0x02): continuous
    uint8_t id[3] = {}; i2cRead(0x1E, 0x0A, id, 3); i2cWrite(0x1E, 0x00, 0x78); i2cWrite(0x1E, 0x01, 0x60); i2cWrite(0x1E, 0x02, 0x00); magChip = MAG_HMC; Serial.printf("MAG HMC5883L found (id %c%c%c)\n", id[0], id[1], id[2]); return true; }
  return false;
}
// returns the reading in microtesla in the MODULE's axes
bool magRead(mag::V &out) {
  uint8_t b[6]; float x, y, z; ++magReads;
  if (magChip == MAG_HMC) { if (!i2cRead(0x1E, 0x03, b, 6)) return false; x = (int16_t)(b[0] << 8 | b[1]); z = (int16_t)(b[2] << 8 | b[3]); y = (int16_t)(b[4] << 8 | b[5]); const float k = 100.0f / HMC_LSB_PER_GAUSS; x *= k; y *= k; z *= k; if (b[0] == 0xF0 || b[2] == 0xF0 || b[4] == 0xF0) magSaturated = true; }   // HMC order is X, Z, Y; a raw value of -4096 (0xF000) means the sensor overflowed
  else if (magChip == MAG_QMCP) { uint8_t st = 0; if (!i2cRead(0x2C, 0x09, &st, 1)) { ++magFail; return false; } if (!(st & 1)) { ++magNoNew; return false; } if (!i2cRead(0x2C, 0x01, b, 6)) { ++magFail; return false; } x = (int16_t)(b[0] | b[1] << 8); y = (int16_t)(b[2] | b[3] << 8); z = (int16_t)(b[4] | b[5] << 8); const float k = 100.0f / 3750.0f; x *= k; y *= k; z *= k; }   // +-8 gauss range: 3750 LSB/gauss
  else if (magChip == MAG_QMC) { uint8_t st = 0; if (!i2cRead(0x0D, 0x06, &st, 1) || !(st & 1)) return false; if (!i2cRead(0x0D, 0x00, b, 6)) return false; x = (int16_t)(b[0] | b[1] << 8); y = (int16_t)(b[2] | b[3] << 8); z = (int16_t)(b[4] | b[5] << 8); const float k = 100.0f / 12000.0f; x *= k; y *= k; z *= k; }   // 12000 LSB/gauss at +-2 gauss
  else return false;
  { static float px = 1e9f, py = 1e9f, pz = 1e9f; if (x == px && y == py && z == pz) ++magRepeat; px = x; py = y; pz = z; }
  out = {x, y, z};   // module axes; calibrate() first, then magMap()
  return true;
}
void magSave() {
  Preferences p; p.begin("mag", false); float v[13] = {magCal.offset.x, magCal.offset.y, magCal.offset.z, magCal.radius, magFus.sign, (float)magMapIdx, 0.0f, (float)(1000 + magAxisIdx), 0, 0, 0, 0, 0};   // v[6] was used by the old axis learner: left unused so its stale value is never read again
  p.putBytes("cal", v, sizeof v); p.putBytes("A", &magCal.A, sizeof magCal.A); p.putBool("valid", magCal.valid); p.putBool("on", magEnabled); p.end();
}
void magLoad() {
  Preferences p; p.begin("mag", true); float v[13]; if (p.getBytesLength("cal") == sizeof v && p.getBytesLength("A") == sizeof magCal.A) { p.getBytes("cal", v, sizeof v); p.getBytes("A", &magCal.A, sizeof magCal.A);
    magCal.offset = {v[0], v[1], v[2]}; magCal.radius = v[3]; magFus.sign = v[4] == 0 ? 1.0f : v[4]; magMapIdx = (uint8_t)((int)v[5] & 15); { int sl = (int)v[7]; magAxisIdx = (sl >= 1000 && sl <= 1048) ? sl - 1000 : 48; } magCal.valid = p.getBool("valid", false); } magEnabled = p.getBool("on", true); p.end();
}
struct MagStat { bool on = false; int n = 0; double s[3] = {0, 0, 0}, q[3] = {0, 0, 0}; float lo[3] = {0, 0, 0}, hi[3] = {0, 0, 0}, prev[3] = {0, 0, 0}; int jumps = 0; } magStat;
void magStatFeed(mag::V r) {   // called by magFuse with every raw reading while MAGSTAT runs
  float v[3] = {r.x, r.y, r.z};
  if (magStat.n == 0) for (int k = 0; k < 3; ++k) { magStat.lo[k] = magStat.hi[k] = v[k]; magStat.prev[k] = v[k]; }
  for (int k = 0; k < 3; ++k) { magStat.s[k] += v[k]; magStat.q[k] += (double)v[k] * v[k]; if (v[k] < magStat.lo[k]) magStat.lo[k] = v[k]; if (v[k] > magStat.hi[k]) magStat.hi[k] = v[k]; if (fabsf(v[k] - magStat.prev[k]) > 6.0f) ++magStat.jumps; magStat.prev[k] = v[k]; }
  if (++magStat.n >= 150) { magStat.on = false; Serial.printf("MAGSTAT %d readings with the board lying still (uT):\n", magStat.n);
    const char *ax = "xyz"; for (int k = 0; k < 3; ++k) { double m = magStat.s[k] / magStat.n, sd = sqrt(fmax(0, magStat.q[k] / magStat.n - m * m)); Serial.printf("  %c mean %7.2f  std %5.2f  min %7.2f  max %7.2f  (peak-to-peak %.2f)\n", ax[k], m, sd, magStat.lo[k], magStat.hi[k], magStat.hi[k] - magStat.lo[k]); }
    Serial.printf("  jumps of more than 6 uT between two readings: %d  (0 is clean; several means spikes)\n", magStat.jumps); Serial.println("  Good: std under 0.5 and no jumps. Repeat with the backlight dimmed, then with something playing, to find what disturbs it."); }
}
// ---- called by the flight task about every 20 ms; true = `mImu` is a usable calibrated field in the IMU's axes (the board frame from magMap, turned to the IMU frame) ----
bool magSample(fl::V3 &mImu, float &strength) {
  if (magChip == MAG_NONE) return false;
  mag::V raw; if (!magRead(raw)) return false;
  if (magStat.on) magStatFeed(raw);
  if (magCalibrating) { magCol.add(raw); return false; }
  if (!magCal.valid) return false;
  mag::V cm = mag::calibrate(magCal, raw); magLastMod = {cm.x, cm.y, cm.z}; mag::V c = magMap(cm); strength = mag::len(c) / magCal.radius; magStrengthNow = strength; magHeadingNow = mag::heading(c, 0, 0); magFresh = true;
  if (!magEnabled || magAxisRunning) return false;
  extern fl::Axes gaxes; mImu = gaxes.swapXY ? fl::V3{c.x, c.y, c.z} : fl::V3{-c.y, c.x, c.z};   // board frame (x forward, y left) -> IMU frame: forward is IMU +y unless the axes are swapped
  magLastBuiltIn = mImu;
  if (magAxisIdx < 48) mImu = fl::AxisFit::cand(magAxisIdx, magLastMod);   // fixed by MAGAXES
  magLastImu = mImu; return true;
}
// Read up to 16 registers starting at r from device a and print them as hex: enough to recognise a chip by its ID register or by a changing data block.
void i2cDump(uint8_t a, uint8_t r, int n) { uint8_t b[16]; if (n > 16) n = 16; if (!i2cRead(a, r, b, n)) { Serial.printf("  0x%02X reg 0x%02X: no answer\n", a, r); return; } Serial.printf("  0x%02X reg 0x%02X:", a, r); for (int i = 0; i < n; ++i) Serial.printf(" %02X", b[i]); Serial.println(); }
// Outside the game no flight loop calls magFuse, so MAGSTAT and MAGCAL would never get a sample. This is called from loop() about every 20 ms and feeds them when the game is not running.
extern volatile uint8_t appMode;   // GameLink.h; the compass app (mode 2) reads the chip itself, so only the aquarium (mode 0) needs this
void magRecReport() {
  magRec.finished = false; const fl::AxisFit &f = magRec.fit;
  Serial.printf("MAGREC kept %d samples; skipped: field strength out of range %d, hand accelerating %d, spinning too fast %d\n", f.n, magRec.dropStr, magRec.dropAcc, magRec.dropSpin);
  if (f.n < 150) { Serial.println("MAGREC too few usable samples (150 needed). Look at the skip counts: strength = the compass reads a field that is too strong or weak (calibration / loud nearby magnet); accelerating = move more smoothly; spinning = turn the board more slowly."); return; }
  Serial.printf("MAGREC %d samples. The board's up vector travelled %.2f (needs more than 0.8: tilt, flip, stand it on edges and turn it during the 45 s, or the axes cannot be told apart)\n", f.n, f.excite());
  bool used[fl::AxisFit::NC] = {}; int best = -1;
  for (int r = 0; r < 5; ++r) { int b = -1; float bs = 9; for (int k = 0; k < fl::AxisFit::NC; ++k) if (!used[k] && f.swing(k) < bs) { bs = f.swing(k); b = k; } used[b] = true; if (r == 0) best = b;
    if (b == 48) Serial.printf("  #%d  the BUILT-IN mapping (what the board uses now): swing %.4f\n", r + 1, bs);
    else if (b < 24) Serial.printf("  #%d  rotation %d  (apply with MAGAXES %d): swing %.4f\n", r + 1, b, b, bs);
    else Serial.printf("  #%d  MIRROR %d (MAGAXES %d): swing %.4f  a mirror cannot be a mounting: suspect the calibration or the sensor\n", r + 1, b - 24, b, bs); }
  Serial.printf("  for comparison: built-in %.4f, MAGAXES now %d (48 = built-in).  score = variance of the field's vertical part in the world: 0 = correct; a good mapping is under about 0.005, a wrong one is above 0.03\n", f.swing(48), magAxisIdx);
  // Verdict from RATIOS, not from an absolute level (the attitude used here comes from the gyro filter and is a few degrees off while the board moves, so even the right mapping scores > 0).
  // Only proper rotations (0..23) can be a mounting: the 24..47 "mirrors" include the plain inversion -R, which has exactly the same vertical-part variance as R and is no physical choice.
  int br = 0; for (int k = 1; k < 24; ++k) if (f.swing(k) < f.swing(br)) br = k;
  float second = f.swing(48); for (int k = 0; k < 24; ++k) if (k != br && f.swing(k) < second) second = f.swing(k);
  Serial.printf("  best proper rotation: %d (score %.4f); the next best choice (any other rotation or the built-in) scores %.4f: %.1f times worse. The built-in scores %.4f.\n", br, f.swing(br), second, f.swing(br) > 1e-6f ? second / f.swing(br) : 999.0f, f.swing(48));
  if (f.excite() <= 0.8f) Serial.println("  verdict: not conclusive: the board was not tilted enough (see the line above)");
  else if (f.swing(48) <= f.swing(br) * 1.3f) Serial.println("  verdict: the built-in mapping is as good as the best rotation: the axes are fine, look elsewhere");
  else if (second > 2.5f * f.swing(br) && f.swing(48) > 2.5f * f.swing(br)) Serial.printf("  verdict: the built-in mapping is WRONG and rotation %d is clearly right. Send MAGAXES %d, then test: turn 70 deg flat and hold. (MAGAXES 48 goes back to the built-in.)\n", br, br);
  else Serial.println("  verdict: not conclusive: no rotation stands out clearly (move through more poses)");
}
// Serial version of the coverage map: three 3 x 3 layers, 'X' = reached, '.' = not yet, '#' = the middle (not a direction). Top of each grid = the top of the screen.
void magPrintCoverage() {
  bool cell[27]; int k = mag::coverage(magCol.p, magCol.n, [](mag::V v) { return magMap(v); }, cell);
  Serial.printf("MAGCAL directions reached: %d of 26 (aim for 24 or more)\n", k);
  const char *name[3] = {"screen DOWN", "edge ring  ", "screen UP  "};
  Serial.print("   "); for (int l = 0; l < 3; ++l) Serial.printf("%s   ", name[l]); Serial.println();
  for (int row = 0; row < 3; ++row) { Serial.print("   "); for (int l = 0; l < 3; ++l) { for (int col = 0; col < 3; ++col) { int id = col + 3 * (2 - row) + 9 * l; Serial.print(id == 13 ? '#' : cell[id] ? 'X' : '.'); Serial.print(' '); } Serial.print("         "); } Serial.println(); }
  if (k < 24) { int cnt[3] = {0, 0, 0}; for (int i = 0; i < 27; ++i) if (cell[i]) ++cnt[i / 9]; int worst = cnt[0] <= cnt[2] ? 0 : 2; if (cnt[1] < cnt[worst]) worst = 1;
    Serial.println(worst == 0 ? "   missing most: SCREEN-DOWN directions: turn the board screen-down and tilt it around" : worst == 2 ? "   missing most: SCREEN-UP directions: hold it screen-up and tilt it around" : "   missing most: the EDGE ring: spin it flat, then stand it on its edges"); }
}
// during MAGCAL: print the map every 5 s so you can see it fill up (Serial)
void magCalProgress(uint32_t now) { static uint32_t at = 0; if (!magCalibrating) { at = 0; return; } if (!at) at = now; if (now - at >= 5000) { at = now; Serial.printf("MAGCAL so far: %d points\n", magCol.n); magPrintCoverage(); } }
void magIdleTick(uint32_t now) {
  magCalProgress(now);   // runs in every mode (the aquarium, the game, the compass and field apps all reach loop() first)
  if (magRec.finished) magRecReport();
  static uint32_t last = 0; if (now - last < 20) return; last = now;
  if (magChip == MAG_NONE || appMode != 0 || (!magStat.on && !magCalibrating)) return;
  mag::V raw; if (!magRead(raw)) return; if (magStat.on) magStatFeed(raw); if (magCalibrating) magCol.add(raw);
}
// ---- MAGCAL as two functions, so the serial command AND the menu on the board (no computer needed) run the same code. ----
// magCalAuto: when set, the board ends the collection by itself as soon as the fit is already good (14 of 26 directions reached, 60+ kept points, a trial fit that is round and has covered all 8 octants), or after 90 s; magCalMsg is the line the screen shows.
// (A simulation of a hand-turned module with a strong soft-iron stretch: from 14 directions the fit already points within 0.5 deg; asking for 24 directions only added time, the old way took 15-20 min.)
volatile bool magCalAuto = false; uint32_t magCalStartedAt = 0; char magCalMsg[48] = ""; int magCalLastK = 0;
bool magCalBegin(bool autoStop) {
  if (magChip == MAG_NONE) { Serial.println("MAG no magnetometer: run I2CSCAN, check the wiring"); snprintf(magCalMsg, sizeof magCalMsg, "no compass chip"); return false; }
  magCol.reset(); magCalibrating = true; magCalAuto = autoStop; magCalStartedAt = millis(); magCalLastK = 0; snprintf(magCalMsg, sizeof magCalMsg, "turn it every way");
  Serial.println("MAGCAL collecting: turn the board slowly through ALL directions (flip it, stand it on every edge, spin it) for about 25 s, then send MAGDONE. Keep it away from your phone and the table's steel.");
  return true;
}
// Finish: fit, check, save. Returns true if a new calibration was saved. magCalMsg tells the screen what happened.
bool magCalFinish() {
  magCalibrating = false; magCalAuto = false; mag::Cal nc; Serial.printf("MAGCAL collected %d well spread points\n", magCol.n);
  magPrintCoverage();
  { mag::Cal ls, old; bool okLS = mag::fitLS(magCol.p, magCol.n, ls), okOld = mag::fitRobust(magCol.p, magCol.n, old);   // both fits; the rounder one wins
    if (!okLS && !okOld) { Serial.println("MAGCAL failed: too few points or the board was not turned in all directions"); snprintf(magCalMsg, sizeof magCalMsg, "FAILED: turn it more"); return false; }
    if (okLS && (!okOld || ls.roundness <= old.roundness)) { nc = ls; Serial.printf("MAGCAL least-squares fit used: roundness %.1f%% (the older fit: %s)\n", ls.roundness * 100, okOld ? "worse" : "failed"); }
    else { nc = old; Serial.printf("MAGCAL older fit used: roundness %.1f%% (least-squares: %s)\n", old.roundness * 100, okLS ? "not better" : "failed"); } }
  if (nc.coverage < 0.99f || nc.roundness > 0.20f) { Serial.println("MAGCAL rejected: coverage under 99% or roundness over 20%. The previous calibration is kept. Repeat, flipping the board upside down too."); snprintf(magCalMsg, sizeof magCalMsg, "rejected: flip it too"); return false; }
  magCal = nc; magFus.recenter(); ahrs9.resetMag(); magSave();
  Serial.printf("MAGCAL done. roundness %.1f%% over all points, %.1f%% over the best %d (under 3%% is good, over 8%% is poor)  coverage %.0f%%  offset (%.1f %.1f %.1f) uT  field %.1f uT\n", nc.roundness * 100, nc.roundTrim * 100, nc.samples - nc.dropped, nc.coverage * 100, nc.offset.x, nc.offset.y, nc.offset.z, nc.radius);
  Serial.print("  mean radius per octant (+x+y+z ... see the order x,y,z>0), as a fraction of the field:"); for (int o = 0; o < 8; ++o) Serial.printf(" %s%.2f", nc.octN[o] ? "" : "(none) ", nc.octN[o] ? nc.octR[o] / nc.radius : 0.0f); Serial.println();
  if (nc.roundTrim < 0.05f && nc.roundness > 0.08f) Serial.println("  note: the best 85% of the points fit well: a few bad samples spoil the rest (a current spike, a knock). Repeat more slowly.");
  snprintf(magCalMsg, sizeof magCalMsg, "DONE: round %.1f%%", nc.roundness * 100); return true;
}
// Called every frame while a MAGCAL started from the menu is running: ends it by itself.
void magCalAutoTick(uint32_t now, int dirsReached) {
  if (!magCalibrating || !magCalAuto) return; magCalLastK = dirsReached;
  static uint32_t lastTry = 0; bool enough = false;
  if (dirsReached >= 14 && magCol.n >= 60 && now - lastTry >= 700) { lastTry = now; mag::Cal t; enough = mag::fitLS(magCol.p, magCol.n, t) && t.coverage >= 0.99f && t.roundness < 0.05f; }   // a trial fit about once a second
  bool timeout = now - magCalStartedAt > 90000;
  if (enough || timeout) magCalFinish();
}
bool magCommand(const String &c) {
  if (c == "MAGSTAT") { if (magChip == MAG_NONE) { magLoad(); magInit(); } magStat = MagStat(); magStat.on = true; Serial.println("MAGSTAT: hold the board STILL for about 3 s"); return true; }
  if (c == "MAGDUMP") {   // the points the last MAGCAL used, one per line (raw uT): paste them back so the fit can be checked offline
    Serial.printf("MAGDUMP %d points (raw uT, module axes before MAG_MAP):\n", magCol.n); for (int i = 0; i < magCol.n; ++i) Serial.printf("%.2f %.2f %.2f\n", magCol.p[i].x, magCol.p[i].y, magCol.p[i].z); Serial.println("MAGDUMP end"); return true; }
  if (c == "MAGPROBE") {   // what answers at the addresses a magnetometer can live at, and what do its registers say? No wiring change needed.
    Serial.println("MAGPROBE: 0x1E = HMC5883L (id regs 0x0A..0x0C read 'H43'), 0x0D = QMC5883L (id reg 0x0D = 0xFF), 0x2C = QMC5883P (id reg 0x00 = 0x80), 0x0C = AK8963 / AK09918, 0x30 = MMC5983, 0x1C/0x1E = LIS3MDL (id reg 0x0F = 0x3D), 0x10 = BMM150 (id reg 0x40 = 0x32)");
    const uint8_t addr[] = {0x1E, 0x0D, 0x2C, 0x0C, 0x30, 0x1C, 0x10, 0x7E};
    for (uint8_t a : addr) { Wire.beginTransmission(a); if (Wire.endTransmission() != 0) { Serial.printf("  0x%02X: nothing\n", a); continue; } Serial.printf("  0x%02X: ANSWERS\n", a); i2cDump(a, 0x00, 16); if (a == 0x1E) i2cDump(a, 0x0A, 3); if (a == 0x1C) i2cDump(a, 0x0F, 1); if (a == 0x10) i2cDump(a, 0x40, 1); }
    // is 0x2C a magnetometer? read its data block twice while you turn the board: the numbers must change
    Serial.println("MAGPROBE: reading 0x2C data registers 5 times, 300 ms apart (turn or shake the board now)"); for (int k = 0; k < 5; ++k) { i2cDump(0x2C, 0x01, 8); delay(300); }
    return true; }
  // The chip is normally probed when the game starts. The commands below may be sent from the aquarium too, so probe on demand (cheap, and it also picks up a module wired after boot).
  if (magChip == MAG_NONE && (c == "MAGINFO" || c == "MAGCAL" || c == "MAGDONE" || c == "MAGAXIS" || c == "MAGON")) { magLoad(); if (!magInit()) Serial.println("MAG nothing answers at 0x1E (HMC5883L) or 0x0D (QMC5883L): run I2CSCAN, check SDA / SCL / 3V3 / GND and the solder joints"); }
  if (c == "I2CSCAN") { i2cScan(); return true; }
  if (c == "MAGINFO") {
    Serial.printf("MAG saturated=%d (1 = the reading overflowed: lower the gain or move the module away from the speaker)\n", (int)magSaturated); magSaturated = false;
    Serial.printf("MAG chip=%s enabled=%d calibrated=%d offset=(%.1f %.1f %.1f) radius=%.1f sign=%+.0f\n", magChip == MAG_HMC ? "HMC5883L" : magChip == MAG_QMC ? "QMC5883L" : magChip == MAG_QMCP ? "QMC5883P" : "none", magEnabled, magCal.valid, magCal.offset.x, magCal.offset.y, magCal.offset.z, magCal.radius, magFus.sign);
    Serial.printf("  compass lock: used %d rejected %d (field strength off %d, hand accelerating %d, dip angle off %d), gyro clipped %d times, last error %.1f deg, axes %d (the compass is never switched off by the filter)\n", ahrs9.used, ahrs9.rejected, ahrs9.rejStr, ahrs9.rejAcc, ahrs9.rejDip, ahrs9.satHits, ahrs9.err * 57.3f, magAxisIdx);
    Serial.printf("  compass reads: %lu tried, %lu had no new sample, %lu repeated the previous numbers, %lu bus errors (during a game the flight loop reads this chip too: lots of 'no new sample' or 'repeated' means the field is sampled too rarely to follow a turn)\n", (unsigned long)magReads, (unsigned long)magNoNew, (unsigned long)magRepeat, (unsigned long)magFail);
    mag::V r; if (magRead(r)) { mag::V cc = mag::calibrate(magCal, r); Serial.printf("  raw (%.1f %.1f %.1f) uT  strength now %.2f of calibrated (1.00 = perfect)\n", r.x, r.y, r.z, magCal.valid ? mag::len(cc) / magCal.radius : 0.0f); } else Serial.println("  (no fresh compass sample right now)");
    return true; }
  if (c == "MAGREC") { magRec.fit = fl::AxisFit(); magRec.t = 0; magRec.dropStr = magRec.dropAcc = magRec.dropSpin = 0; magRec.finished = false; magRec.on = true; Serial.println("MAGREC recording 45 s: start a game, then tilt the board over, flip it, stand it on edges and turn it, through many different poses. The yaw lock is paused meanwhile and nothing is changed."); return true; }
  if (c.startsWith("MAGAXES")) { int n = c.length() > 7 ? c.substring(7).toInt() : -2; if (n >= 0 && n <= 48) { magAxisIdx = n; ahrs9.resetMag(); magSave(); } Serial.printf("MAGAXES %d (0..47 = a fixed axis rotation found by MAGREC, 48 = the built-in mapping)\n", magAxisIdx); return true; }
  if (c.startsWith("MAGMAP")) { int n = c.length() > 6 ? c.substring(6).toInt() : -1; if (n >= 0 && n <= 15) { magMapIdx = n; magSave(); } Serial.printf("MAGMAP %d (0..15: bits0-1 = turned 0/90/180/270 deg, bit2 = upside down, bit3 = mirror)\n", (int)magMapIdx); return true; }
  if (c == "MAGOFF") { magEnabled = false; magSave(); Serial.println("MAG yaw correction off"); return true; }
  if (c == "MAGON") { magEnabled = true; magSave(); Serial.println("MAG yaw correction on"); return true; }
  if (c == "MAGCAL" || c == "MAGDONE") {
    if (!magCalibrating) { magCalBegin(false); return true; }
    magCalFinish();
    if (magCal.coverage < 0.99f) Serial.println("  warning: some directions were never visited; repeat and flip the board upside down too");
    if (magCal.roundness > 0.08f) Serial.println("  warning: the field is not constant when the board turns: a magnet or steel moves with the sensor, or a current changes. Move the module farther from the speaker.");
    return true; }
  if (c == "MAGAXIS") { if (!magCal.valid) { Serial.println("MAG calibrate first (MAGCAL)"); return true; } magAxisRunning = true; magAxisH0 = magHeadingNow; magAxisYaw = 0; Serial.println("MAGAXIS: now turn the board flat on the table by about 90 degrees counter-clockwise (seen from above), then send MAGAXISDONE"); return true; }
  if (c == "MAGAXISDONE") { magAxisRunning = false; float dh = mag::wrapPi(magHeadingNow - magAxisH0); if (fabsf(dh) < 0.6f) { Serial.printf("MAGAXIS the heading moved only %.0f deg: turn it further\n", dh * 57.3f); return true; }
    magFus.sign = dh < 0 ? 1.0f : -1.0f; magFus.recenter(); magSave(); Serial.printf("MAGAXIS heading moved %+.0f deg for a counter-clockwise turn -> sign %+.0f stored\n", dh * 57.3f, magFus.sign); return true; }
  return false;
}
