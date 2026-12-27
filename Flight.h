#pragma once
// Drone simulator core. Pure C++ (no Arduino deps) so it is tested on a PC (tests/flight_test.cpp).
// World axes (m): x east, y north, z up. Drone body: x forward, y left, z up.
// Positive pitch = nose down (flies forward). Positive roll = banks right (flies right). Positive yaw = turns left.
#include <math.h>
#include <string.h>
#include "Obstacles.h"
#include <stdint.h>
#include "World.h"
namespace fl {
struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float len(V3 a) { return sqrtf(dot(a, a)); }
constexpr float PI_F = 3.14159265f, D2R = PI_F / 180, G = 9.81f;
inline float wrapPi(float a) { while (a > PI_F) a -= 2 * PI_F; while (a < -PI_F) a += 2 * PI_F; return a; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// ---- Terrain: a deterministic height field, identical in the browser (GamePage.h). Flat around the landing pad at the origin. ----
// The world lives in World.h (mountains, valley, roads, villages); flight physics only needs its height and slope.
// Real-map mode: heights come from a gridded city pack (int16 metres above the pack's base level), bilinear, same as the browser's gridAt().
// The browser adds ~2 m of fine relief on top; the flight model uses the grid only, which is within a couple of metres of what is drawn.
struct RealGrid { const int16_t *h = nullptr; int n = 0; float half = 0, inv = 1, fade = 0; };   // inv = metres per stored unit (1 for the old maps, 0.1 for decimetres)
inline RealGrid &realGrid() { static RealGrid g; return g; }
inline float edgeK(const RealGrid &g, float x, float y) {   // 1 inside the pack, falling to 0 over g.fade metres outside it
  if (g.fade <= 0) return 1; float d = fmaxf(fmaxf(fabsf(x) - g.half, fabsf(y) - g.half), 0.0f), k = 1 - d / g.fade; return k > 0 ? k : 0; }
inline float realHeight(float x, float y) {
  const RealGrid &g = realGrid(); float step = 2 * g.half / (g.n - 1);
  float gx = clampf((x + g.half) / step, 0, g.n - 1.001f), gy = clampf((y + g.half) / step, 0, g.n - 1.001f); int i = (int)gx, j = (int)gy; float fx = gx - i, fy = gy - j;
  float h00 = g.h[j * g.n + i], h10 = g.h[j * g.n + i + 1], h01 = g.h[(j + 1) * g.n + i], h11 = g.h[(j + 1) * g.n + i + 1];
  return (h00 + (h10 - h00) * fx + (h01 - h00) * fy + (h00 - h10 - h01 + h11) * fx * fy) * g.inv * edgeK(g, x, y);
}
inline float terrainH(float x, float y) { return realGrid().h ? realHeight(x, y) : wd::terrainHeight(x, y); }
inline V3 terrainNormal(float x, float y) {
  const float e = 0.5f;
  float dx = (terrainH(x + e, y) - terrainH(x - e, y)) / (2 * e), dy = (terrainH(x, y + e) - terrainH(x, y - e)) / (2 * e);
  float n = sqrtf(dx * dx + dy * dy + 1); return {-dx / n, -dy / n, 1 / n};
}

// ---- Board attitude (Madgwick; accelerometer keeps roll/pitch absolute, yaw is gyro-only and relative) ----
struct Quat { float w = 1, x = 0, y = 0, z = 0; };
inline Quat qmul(Quat a, Quat b) {
  return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
          a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}
inline Quat qconj(Quat q) { return {q.w, -q.x, -q.y, -q.z}; }
inline V3 qrot(Quat q, V3 v) { Quat r = qmul(qmul(q, Quat{0, v.x, v.y, v.z}), qconj(q)); return {r.x, r.y, r.z}; }
// Axis check. Which rotation takes the calibrated field from the MODULE's axes to the IMU's axes? The earth's field is fixed in the world, so with the right rotation R and the true attitude q
// the vector q*(R c) never moves however the board is turned; every wrong R makes it swing. Candidates 0..23 = the proper rotations, 24..47 = their mirror images (a diagnosis only: a
// mounting cannot mirror), 48 = what the firmware does now (passed in by the caller). swing(k) = 1 - |mean of the unit vectors|^2: 0 = never moves. Used by MAGREC, never while flying.
struct AxisFit {
  static constexpr int NC = 49; int n = 0; float sz[NC] = {}, sz2[NC] = {}; V3 upLo = {9, 9, 9}, upHi = {-9, -9, -9};
  static V3 cand(int k, V3 c) {
    static const int P[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}}; static const int par[6] = {1, -1, -1, 1, 1, -1};
    bool mir = k >= 24; if (mir) k -= 24; int p = k / 4, s = k % 4; float a[3] = {c.x, c.y, c.z}, sg0 = (s & 1) ? -1.f : 1.f, sg1 = (s & 2) ? -1.f : 1.f, sg2 = par[p] * sg0 * sg1 * (mir ? -1.f : 1.f);
    return {sg0 * a[P[p][0]], sg1 * a[P[p][1]], sg2 * a[P[p][2]]};
  }
  void add(Quat q, V3 mod, V3 builtIn) {
    float l = len(mod), lb = len(builtIn); if (l < 1e-3f || lb < 1e-3f) return; mod = mod * (1 / l); builtIn = builtIn * (1 / lb);
    for (int k = 0; k < NC; ++k) { float z = qrot(q, k < 48 ? cand(k, mod) : builtIn).z; sz[k] += z; sz2[k] += z * z; }   // only the vertical component: a yaw drift cannot change it
    V3 u = qrot(Quat{q.w, -q.x, -q.y, -q.z}, V3{0, 0, 1}); upLo = {fminf(upLo.x, u.x), fminf(upLo.y, u.y), fminf(upLo.z, u.z)}; upHi = {fmaxf(upHi.x, u.x), fmaxf(upHi.y, u.y), fmaxf(upHi.z, u.z)}; ++n;
  }
  float swing(int k) const { if (!n) return 1; float m = sz[k] / n; return fmaxf(0.0f, sz2[k] / n - m * m); }   // variance of the vertical component: 0 = the field never tilts in the world = correct mapping
  float excite() const { return fmaxf(upHi.x - upLo.x, fmaxf(upHi.y - upLo.y, upHi.z - upLo.z)); }   // how far the board's up vector travelled: without tilting, wrong axes cannot be told apart
};
struct BiasEstimator { V3 sum; int n = 0; void add(V3 g) { sum = sum + g; ++n; } V3 bias() const { return n ? sum * (1.0f / n) : V3{}; } };

// Which board edge is "forward", and sign fixes. Default: screen up, sensor +y = top of the screen = forward, +x = right.
// Default: nose = the BOOT/PLUS edge, tail = the USB-C edge (bottom of the screen). Turning the nose 180 deg flips roll and pitch, not yaw.
struct Axes { bool swapXY = false; int signRoll = -1, signPitch = 1, signYaw = 1; };
struct BoardAtt { float roll = 0, pitch = 0, yaw = 0; };
// Attitude relative to `ref`, the pose captured at calibration / recentre: that pose counts as level with zero yaw.
// prevYaw is kept when the board is tipped so far that heading is undefined.
inline BoardAtt boardAttitude(Quat q, Quat ref, const Axes &ax, float prevYaw) {
  Quat dq = qmul(qconj(ref), q);
  V3 up = qrot(qconj(dq), V3{0, 0, 1});
  float ux = ax.swapXY ? up.y : up.x, uy = ax.swapXY ? up.x : up.y;
  BoardAtt b;
  b.pitch = atan2f(-uy, up.z) * ax.signPitch;
  // Roll = the sideways lean AFTER the pitch (a rotation about the board's own long axis), i.e. asin of the sideways component of "up". The older atan2(-ux, up.z) divided by the vertical
  // component, which goes to 0 when the board is pitched ~90 deg: any wobble or a twist about the vertical was blown up into a huge roll (72 deg at pitch 89 for a 3 deg wobble).
  b.roll = asinf(clampf(-ux, -1, 1)) * ax.signRoll;
  // Yaw = the twist of dq about the vertical, from the swing-twist split dq = twist(z) * swing(horizontal axis):
  // pure tilts (swing) read exactly 0, and it stays defined at any tilt, unlike the heading of a projected axis.
  float wz = dq.w * dq.w + dq.z * dq.z;
  b.yaw = wz > 1e-6f ? wrapPi(2.0f * atan2f(dq.z, dq.w)) * ax.signYaw : prevYaw;
  return b;
}
// Roll / pitch with no limit, from the board's up vector u (already in the pilot's frame: x right-ish, y forward-ish as in boardAttitude). The drone's thrust axis for (roll r, pitch p) is
// t = (cos r sin p, -sin r, cos r cos p) at yaw 0. Match t = u: r = asin(-t.y), p = atan2(t.x, t.z). Full circle for pitch, +-90 for roll, so upside down = pitch 180 and nothing is ambiguous.
inline void unlimitedAngles(Quat q, Quat ref, const Axes &ax, float &roll, float &pitch) {
  Quat dq = qmul(qconj(ref), q); V3 up = qrot(qconj(dq), V3{0, 0, 1});
  float ux = ax.swapXY ? up.y : up.x, uy = ax.swapXY ? up.x : up.y;
  // boardAttitude gives pitch = atan2(-uy, up.z) * signPitch and roll = atan2(-ux, up.z) * signRoll. Rebuild the same numbers without the atan2 limits:
  //   sin(pitch)-like part: sp = -uy * signPitch ; sin(roll)-like part: sr = -ux * signRoll ; vertical: up.z. At small tilt this equals the limited version exactly.
  float sp = -uy * ax.signPitch, sr = -ux * ax.signRoll, zz = up.z;
  roll = atan2f(sr, sqrtf(sp * sp + zz * zz)); pitch = atan2f(sp, zz);   // roll +-90, pitch the full circle
}
// How much the yaw command is trusted given how far the board is tipped: 1 up to the gate angle (default 90 deg), fading to 0 at 110 deg. Past 90 deg the board is leaning back and the twist is not a steering gesture.
// The board's yaw is the twist about the vertical; tipped far it is not a deliberate twist but a by-product of the tilt (ill-defined near 90 deg), and since the drone INTEGRATES the
// yaw command, one big tilt-and-return left up to 180 deg of yaw behind. Gating the command by the tilt removes that.
inline float yawGateZ0 = -0.342f;   // cos of the tilt at which the yaw command is 0 (default 110 deg); it is 1 up to yawGateZ0 + yawGateW (default 90 deg). Serial: YAWGATE <deg>
inline float yawGateW = 0.342f;     // fade width in cos units
inline void setYawGate(float deg, float fadeDeg = 20.0f) { yawGateZ0 = cosf((deg + fadeDeg) * D2R); yawGateW = cosf(deg * D2R) - yawGateZ0; }   // steering is full up to `deg` of tilt and fades to 0 over the next `fadeDeg` (default 90 -> 110)
inline float yawTrust(Quat q, Quat ref) { Quat dq = qmul(qconj(ref), q); V3 up = qrot(qconj(dq), V3{0, 0, 1}); return clampf((up.z - yawGateZ0) / yawGateW, 0, 1); }
// Dead band with a soft start: nothing inside dz, then linear up to outMax at `full`.
// expo > 1 makes the centre of the stick gentler and the ends stronger.
inline float deadband(float a, float dz, float full, float outMax, float expo = 1.0f) {
  float m = fabsf(a); if (m <= dz) return 0;
  float k = clampf((m - dz) / (full - dz), 0, 1); if (expo != 1.0f) k = powf(k, expo);
  return (a < 0 ? -1.0f : 1.0f) * k * outMax;
}
// Critically damped second-order follower: no overshoot, smooth start and stop.
struct Smooth2 { float x = 0, v = 0; void update(float target, float dt, float w) { float a = w * w * (target - x) - 2 * w * v; v += a * dt; x += v * dt; } };
struct Lowpass { float y = 0; bool init = false; float update(float x, float dt, float hz) { float a = 1 - expf(-dt * 2 * PI_F * hz); if (!init) { y = x; init = true; } y += (x - y) * a; return y; } };

// ---- Drone ----
struct DroneParams {
  float mass = 0.6f, maxThrustRatio = 3.0f, motorTau = 0.10f;   // max thrust = 3x weight -> hover at ~33% throttle
  float hoverThrottle() const { return 1.0f / maxThrustRatio; }
  float wn = 14.0f, zeta = 0.85f, yawTau = 0.25f;               // attitude loop: natural freq rad/s, damping
  float c1 = 0.42f, c2 = 0.020f;                                // drag: linear kg/s (speed settles in ~1.4 s), quadratic kg/m
  float maxTilt = 55 * D2R, maxPitch = 70 * D2R, maxYawRate = 140 * D2R;   // roll / pitch limits. Altitude can still be held up to ~70 deg at 3x thrust
  bool unlimited = false;                                       // web option "no angle limit": roll / pitch follow the board with no cap (flips, upside down)
  float crashSpeed = 4.0f, crashTilt = 85 * D2R;      // must stay above maxPitch so a hard lean on landing is not a crash
};
struct Drone {
  V3 pos, vel; float roll = 0, pitch = 0, yaw = 0, rollRate = 0, pitchRate = 0, yawRate = 0, thrustEff = 0;
  bool crashed = false, airborne = false; float crashTime = 0;
};
struct Command { float roll = 0, pitch = 0, yawRate = 0, throttle = 0; };   // angles rad, yawRate rad/s, throttle 0..1
inline V3 thrustAxis(const Drone &d) {
  float cr = cosf(d.roll), sr = sinf(d.roll), cp = cosf(d.pitch), sp = sinf(d.pitch), cy = cosf(d.yaw), sy = sinf(d.yaw);
  return {cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp};
}
inline void droneReset(Drone &d) { d = Drone(); }
inline void droneStep(Drone &d, const Command &c, const DroneParams &P, float dt) {
  if (d.crashed) { d.crashTime += dt; return; }
  float thr = clampf(c.throttle, 0, 1);
  d.thrustEff += (thr - d.thrustEff) * (1 - expf(-dt / P.motorTau));
  float T = P.mass * G * P.maxThrustRatio * d.thrustEff;
  float gh = terrainH(d.pos.x, d.pos.y);
  bool grounded = d.pos.z <= gh + 0.001f && !d.airborne;
  if (grounded) {
    if (T * cosf(d.roll) * cosf(d.pitch) > P.mass * G * 1.02f) d.airborne = true;   // lift-off needs throttle just above hoverThrottle()
    else {  // sitting on the ground: attitude settles flat, no sliding
      d.roll *= expf(-8 * dt); d.pitch *= expf(-8 * dt); d.rollRate = d.pitchRate = 0; d.vel = V3{}; d.pos.z = gh;
      d.yaw = wrapPi(d.yaw + c.yawRate * 0.0f);
      return;
    }
  }
  float cr = P.unlimited ? c.roll : clampf(c.roll, -P.maxTilt, P.maxTilt), cp = P.unlimited ? c.pitch : clampf(c.pitch, -P.maxPitch, P.maxPitch);
  float ar = P.wn * P.wn * wrapPi(cr - d.roll) - 2 * P.zeta * P.wn * d.rollRate;   // wrapPi: with no angle limit a flip goes the short way round (inside +-70 deg it changes nothing)
  float ap = P.wn * P.wn * wrapPi(cp - d.pitch) - 2 * P.zeta * P.wn * d.pitchRate;
  d.rollRate += ar * dt; d.pitchRate += ap * dt; d.roll = wrapPi(d.roll + d.rollRate * dt); d.pitch = wrapPi(d.pitch + d.pitchRate * dt);
  { float yr = clampf(c.yawRate, -P.maxYawRate, P.maxYawRate);
    d.yawRate += (yr - d.yawRate) * (1 - expf(-dt / P.yawTau)); d.yaw = wrapPi(d.yaw + d.yawRate * dt); }
  V3 z = thrustAxis(d);
  float sp = len(d.vel);
  V3 acc = z * (T / P.mass) + V3{0, 0, -G} - d.vel * ((P.c1 + P.c2 * sp) / P.mass);
  d.vel = d.vel + acc * dt; d.pos = d.pos + d.vel * dt;
  // Buildings behave like the ground. Roof: land on it (slow and level = parked, fast or steep = crash). Wall: touch it gently and the drone slides along it,
  // hit it faster than crashSpeed and it is a crash. The sphere is pushed out of the building each step, so it never sinks in.
  float surf = terrainH(d.pos.x, d.pos.y); V3 sn = terrainNormal(d.pos.x, d.pos.y);
  if (obs::set().b) {
    auto gz = [](float x, float y) { return terrainH(x, y); };
    const float R = 0.32f;                                                  // the drone's body is about 0.6 m across
    float nx, ny, nz, dep;
    for (int it = 0; it < 3 && obs::contact(d.pos.x, d.pos.y, d.pos.z, R, gz, nx, ny, nz, dep); ++it) {
      V3 n = {nx, ny, nz}; float vn = -dot(d.vel, n);
      d.pos = d.pos + n * dep;                                              // out of the building
      if (vn > 0) {
        bool roof = nz > 0.7f;                                              // a roof counts like level ground: also check the tilt; a wall has no tilt rule (the body is upright against it)
        float tilt = roof ? acosf(clampf(dot(z, n), -1, 1)) : 0.0f;
        if (vn > P.crashSpeed || tilt > P.crashTilt) { d.crashed = true; d.crashTime = 0; d.vel = V3{}; return; }
        d.vel = d.vel + n * vn;                                             // slide along the surface
        d.vel.x *= expf(-(roof ? 6.0f : 2.0f) * dt); d.vel.y *= expf(-(roof ? 6.0f : 2.0f) * dt);
        if (roof) { d.airborne = false; d.vel.z = d.vel.z < 0 ? 0 : d.vel.z; }
      }
    }
  }
  float gh2 = surf;
  if (d.pos.z <= gh2) {
    V3 n = sn;
    float vn = -dot(d.vel, n);                                   // approach speed into the ground along its normal
    if (vn > 0) {
      float tilt = acosf(clampf(dot(z, n), -1, 1));
      if (vn > P.crashSpeed || tilt > P.crashTilt) { d.crashed = true; d.crashTime = 0; d.pos.z = gh2; d.vel = V3{}; return; }
      d.vel = d.vel + n * vn;                                    // slide along the surface
      d.vel.x *= expf(-6 * dt); d.vel.y *= expf(-6 * dt);
      d.airborne = false;
    }
    d.pos.z = gh2;
  }
}

// ---- PLUS button throttle gesture ----
// hold = raise slowly. quick tap then hold = lower slowly. A tap alone = one small step (on release).
struct ThrottleGesture {
  static constexpr uint32_t TAP_MS = 250, PAIR_MS = 400;
  static constexpr float STEP = 0.01f, RAMP = 0.30f, RAMP_MIN = 0.10f, EASE_S = 0.6f;  // ramp eases from RAMP_MIN to RAMP
  bool down = false, lastWasTap = false, paired = false; int mode = 0;  // mode 0 undecided, 1 raise, 2 lower
  uint32_t downAt = 0, upAt = 0, lastNow = 0, modeAt = 0;
  // Returns the throttle change since the previous call.
  float update(bool pressed, uint32_t now) {
    float delta = 0, dt = lastNow ? (now - lastNow) * 0.001f : 0; lastNow = now;
    if (pressed && !down) { down = true; downAt = now; mode = 0; paired = lastWasTap && (now - upAt) <= PAIR_MS; }
    else if (!pressed && down) {
      down = false;
      if (mode == 0 && now - downAt < TAP_MS) { delta += STEP; lastWasTap = true; upAt = now; } else lastWasTap = false;
    }
    if (down && now - downAt >= TAP_MS) {
      if (mode == 0) { modeAt = now; if (paired) { mode = 2; delta -= STEP; } else mode = 1; }   // lowering also takes back the step of the tap just before
      float e = clampf((now - modeAt) * 0.001f / EASE_S, 0, 1), r = RAMP_MIN + (RAMP - RAMP_MIN) * e * e * (3 - 2 * e);
      delta += (mode == 1 ? r : -r) * dt;
    }
    return delta;
  }
};
}  // namespace fl
