#pragma once
// New attitude estimator + pilot, written from the requirements agreed while debugging (see tests/control9_test.cpp for every case it has to pass):
//   * 9 axes used properly: gyro integrates, the accelerometer pins roll / pitch, the magnetometer pins YAW to the heading saved at calibrate / recentre. The compass is trusted
//     (its calibration reads 1 % round now) but gated: field strength, dip angle, hand acceleration. Nothing is ever learned while flying.
//   * quaternion everywhere, no Euler integration, no gimbal lock, no angle limit unless the pilot stage asks for it.
//   * a clipped gyro (full-scale range hit) is treated as lost angle: the compass pulls it back fast for a few seconds ("mouse at the screen edge").
//   * the compass is never switched off by the filter itself (no latches): it pulls the yaw back to the saved heading, fast when far off; unusable samples are skipped one by one.
//     stateless: no stored neutral. The yaw command works up to 90 deg of tilt, fading out by 110 deg.
#include "Flight.h"
namespace fl {
inline V3 cross3(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline Quat quatNorm(Quat a) { float n = sqrtf(a.w * a.w + a.x * a.x + a.y * a.y + a.z * a.z); return n > 1e-12f ? Quat{a.w / n, a.x / n, a.y / n, a.z / n} : Quat{}; }
inline Quat quatExp(V3 th) { float a = len(th); if (a < 1e-9f) return {1, th.x * 0.5f, th.y * 0.5f, th.z * 0.5f}; float s = sinf(a * 0.5f) / a; return {cosf(a * 0.5f), th.x * s, th.y * s, th.z * s}; }
inline Quat rotWorldZ(Quat q, float ang) { return quatNorm(qmul(Quat{cosf(ang * 0.5f), 0, 0, sinf(ang * 0.5f)}, q)); }   // turn the whole attitude about the world vertical

struct Ahrs9 {
  Quat q; V3 bias;                                // attitude (sensor -> world) and the gyro bias estimate (rad/s)
  // ---- tunables ----
  float kpAcc = 0.8f;                             // accelerometer pull, 1/s (time constant ~1 s when trusted)
  float magTau = 3.0f, magRate = 0.35f;           // compass pull: time constant (s) and the fastest it may turn the yaw (rad/s, = 20 deg/s)
  float magRateBoost = 1.5f, boostSecs = 3.0f;    // after the gyro clipped: pull fast for a few seconds
  float gyroFull = 34.5f;                         // rad/s; the sensor is set to +-2048 dps = 35.74 rad/s
  // ---- state ----
  // The compass pulls the yaw back slowly; err is how far it still has to go. errSm is that remainder, smoothed (1 s), and qCorrected() is the attitude AFTER the remaining pull: the same rotation about
  // the world vertical, so roll and pitch are untouched. The pilot can steer from it, so a yaw that has drifted is corrected at once, not seconds later when the slow pull has finished.
  float errTau = 0.5f, biasGain = 0.06f;   // errTau: smoothing (s) of the pull the compass still has to make (the pilot steers from the attitude with that remainder taken off). biasGain: while the board rests, the compass error also corrects the gyro bias about the vertical (1/s^2): chosen from tests/..., a bigger gain (0.15) chases a wandering field (bias error 0.02 rad/s)
  float errSm = 0, errAge = 99;
  Quat qCorrected() const { return (errAge < 0.5f && boost <= 0) ? rotWorldZ(q, -errSm) : q; }
  V3 gPrev; float gSteady = 1;
  bool have = false, accGood = false; float ref = 0, dip0 = 0, err = 0, boost = 0, clipHold = 0, stillT = 0;
  int used = 0, rejected = 0, rejStr = 0, rejDip = 0, rejAcc = 0, satHits = 0;
  void start(V3 accAvg, V3 gyroBias) {            // at calibration: level the attitude with gravity, take the measured gyro bias, forget the compass reference
    float n = len(accAvg); V3 a = n > 0.5f ? accAvg * (1 / n) : V3{0, 0, 1}; float w = 1 + a.z; V3 ax = {a.y, -a.x, 0};
    if (w < 1e-6f) q = {0, 1, 0, 0}; else { float l = sqrtf(w * w + ax.x * ax.x + ax.y * ax.y); q = {w / l, ax.x / l, ax.y / l, 0}; }
    bias = gyroBias; resetMag(); }
  void resetMag() { have = false; boost = 0; clipHold = 0; errSm = 0; errAge = 99; }
  // gm: raw gyro (rad/s), a: accelerometer (g), dt: step. Called at the gyro rate.
  void update(V3 gm, V3 a, float dt) {
    if (fabsf(gm.x) > gyroFull || fabsf(gm.y) > gyroFull || fabsf(gm.z) > gyroFull) { boost = boostSecs; clipHold = 0; ++satHits; }   // clipped: the angle it lost will be pulled back by the compass
    if (clipHold > 0) clipHold -= dt;
    if (boost > 0) { boost -= dt; if (boost <= 0) clipHold = 2.0f; }   // the angle the compass restored after a clipped gyro is not evidence of a wrong compass: start the budget afresh
    errAge += dt;
    V3 w = gm - bias; float la = len(a), dev = fabsf(la - 1); accGood = la > 0.5f && dev < 0.12f; V3 corr = {0, 0, 0};
    if (la > 0.5f && la < 1.5f) { float trust = expf(-dev * 12.0f) / (1.0f + len(w) * 0.8f); corr = cross3(a * (1 / la), qrot(qconj(q), V3{0, 0, 1})) * (kpAcc * trust); }   // gravity seen vs gravity predicted
    // Resting: the board is still when the RAW gyro reading is steady (it changes little from one sample to the next) and the accelerometer reads 1 g. The gate must not use (reading - bias): a bias
    // that is wrong by more than the gate would never be corrected. A steady raw reading IS the bias, so the estimate follows it with a ~12 s time constant.
    { float dg = len(gm - gPrev); gPrev = gm; gSteady += (dg - gSteady) * (1 - expf(-dt / 0.3f));
      if (gSteady < 0.04f && len(gm) < 0.3f && accGood) { stillT += dt; if (stillT > 0.4f) bias = bias + (gm - bias) * (dt / 12.0f); } else stillT = 0; }
    q = quatNorm(qmul(q, quatExp((w + corr) * dt)));
  }
  // m: calibrated field in the IMU's axes (any length), strength: |field| / calibrated radius, dt: time since the last call (~20 ms)
  void updateMag(V3 m, float strength, float dt) {
    float lm = len(m); if (lm < 1e-6f) return; m = m * (1 / lm);
    V3 wv = qrot(q, m); float hh = sqrtf(wv.x * wv.x + wv.y * wv.y); if (hh < 1e-3f) return;
    float h = atan2f(wv.y, wv.x), dip = atan2f(wv.z, hh);
    if (!have) { if (fabsf(strength - 1) < 0.2f && accGood) { ref = h; dip0 = dip; have = true; } return; }   // the anchor: heading of the field at the neutral pose
    if (fabsf(strength - 1) >= 0.2f) { ++rejected; ++rejStr; return; }
    if (!accGood) { ++rejected; ++rejAcc; return; }
    if (boost > 0 || clipHold > 0) { }   // right after a clipped gyro the attitude (so the dip) is wrong by an unknown angle: let the fast pull-back run without judging the field
    else if (fabsf(wrapPi(dip - dip0)) > 0.35f) { ++rejected; ++rejDip; return; }
    err = wrapPi(h - ref); errSm += wrapPi(err - errSm) * (1 - expf(-dt / errTau)); errAge = 0;
    // No self-shutoff. The compass is the anchor and is never switched off: a field that is out of range or a hand that accelerates is skipped sample by sample (above), nothing more.
    ++used;
    bool fast = boost > 0 || fabsf(err) > 0.5f;   // far off (a knocked attitude or a clipped gyro): pull at the fast rate until it is close again
    float lim = fast ? magRateBoost : magRate, tau = fast ? 0.5f : magTau, a = clampf(-err * (1 - expf(-dt / tau)), -lim * dt, lim * dt);
    q = rotWorldZ(q, a);
    if (biasGain > 0 && gSteady < 0.04f && accGood) { V3 zb = qrot(qconj(q), V3{0, 0, 1}); bias = bias + zb * (clampf(err, -0.6f, 0.6f) * biasGain * dt); }   // a steady yaw error while resting = the gyro bias about the vertical is off
  }
};

struct Pilot {
  // Stateless yaw: the command is the board's twist about the vertical, relative to the pose saved at calibrate / recentre, so it depends on the board's orientation only. There is no stored neutral to
  // follow, capture or drift (those left the neutral parked at arbitrary angles after flips). A twist that is held makes the drone keep turning; putting the board back makes it stop.
  Quat ref; Axes ax; bool unl = false;
  float yawDead = 2 * D2R, tiltDead = 6 * D2R, tiltFull = 40 * D2R, pitchFull = 50 * D2R, expo = 1.5f, resp = 12.0f;
  float prevYaw = 0, trust = 1; Smooth2 sr, sp, sy; Lowpass lr, lp;
  void recentre(Quat q) { ref = q; prevYaw = 0; sr = sp = sy = Smooth2(); lr = lp = Lowpass(); }   // the pose now is level with zero yaw: calibrate / recentre
  Command step(Quat q, float spin, float dt, const DroneParams &P) {
    (void)spin;
    BoardAtt b = boardAttitude(q, ref, ax, prevYaw); prevYaw = b.yaw; trust = yawTrust(q, ref);
    float d = clampf(b.yaw, -2.6f, 2.6f);   // near +-180 deg the sign flips with every tiny wobble: hold it at ~150 deg (the command is already at its maximum there)
    float yt = deadband(d, yawDead, 70 * D2R, P.maxYawRate, 1.4f) * trust; sy.update(yt, dt, resp);
    Command c; c.yawRate = sy.x;
    if (unl) { float ur, up; unlimitedAngles(q, ref, ax, ur, up); c.roll = fabsf(ur) < tiltDead ? 0.0f : ur; c.pitch = fabsf(up) < tiltDead ? 0.0f : up; }
    else { float rt = deadband(lr.update(b.roll, dt, 6), tiltDead, tiltFull, P.maxTilt, expo), pt = deadband(lp.update(b.pitch, dt, 6), tiltDead, pitchFull, P.maxPitch, expo); sr.update(rt, dt, resp); sp.update(pt, dt, resp); c.roll = sr.x; c.pitch = sp.x; }
    return c;
  }
};
}  // namespace fl
