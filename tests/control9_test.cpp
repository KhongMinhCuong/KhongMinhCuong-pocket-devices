// Build/run: g++ -std=c++17 -O1 -o /tmp/control9_test tests/control9_test.cpp && /tmp/control9_test
// The new controller (Control9.h: Ahrs9 + Pilot) against every failure seen while flying. Chain = gyro (bias, noise, full-scale clipping, scale error) + accelerometer + magnetometer (rigid module,
// calibrated to ~1 % round, small noise) -> Ahrs9 -> Pilot -> droneStep. A case passes when the drone does not turn on its own after the board is back and still, the filter's yaw stays near the truth,
// and (for steering cases) the drone does turn.
#include <initializer_list>
#include <functional>
#include <stdio.h>
#include <stdlib.h>
#include "../Control9.h"
using namespace fl;
static float rnd() { return rand() / (float)RAND_MAX - 0.5f; }
static Quat rz(float a) { return {cosf(a / 2), 0, 0, sinf(a / 2)}; }
static Quat rx(float a) { return {cosf(a / 2), sinf(a / 2), 0, 0}; }
static Quat ry(float a) { return {cosf(a / 2), 0, sinf(a / 2), 0}; }
static float ss(float u) { u = clampf(u, 0, 1); return u * u * (3 - 2 * u); }
static Quat axisAngle(V3 ax, float a) { float l = len(ax); ax = ax * (1 / l); float sn = sinf(a / 2); return {cosf(a / 2), ax.x * sn, ax.y * sn, ax.z * sn}; }
static Quat fromRv(V3 r) { float a = len(r); if (a < 1e-9f) return {1, 0, 0, 0}; float s = sinf(a / 2) / a; return {cosf(a / 2), r.x * s, r.y * s, r.z * s}; }
struct Cfg { bool unl = false, compass = true, mirror = false, stuck = false; float bias = 0.012f, fullScale = 35.74f, gyroScale = 0.0f; };
struct Out { float turned = 0, peak = 0, estErr = 0, tiltErr = 0; bool bad = false; };
static Out sim(const std::function<Quat(float)> &qf, float T, float tAfter, const Cfg &c) {
  Axes ax; Quat prev = qf(0); Ahrs9 ah; Pilot pl; pl.ax = ax; pl.unl = c.unl; Drone d; DroneParams P; P.unlimited = c.unl; setYawGate(90);
  d.pos = {0, 0, 400}; d.airborne = true; d.thrustEff = P.hoverThrottle();
  const V3 earth = {cosf(18 * D2R) * 40, 0, -sinf(18 * D2R) * 40}; const V3 btrue = {c.bias, -c.bias * 0.5f, c.bias * 0.3f}; const float dt = 0.002f;
  ah.start(qrot(qconj(prev), V3{0, 0, 1}), btrue + V3{0.003f, -0.002f, 0.001f}); ah.q = prev; pl.recentre(ah.q);
  float yaw0 = 0; bool started = false; Out r;
  for (int i = 0; i < (int)(T / dt); ++i) { float t = i * dt;
    Quat q = qf(t), dq = qmul(qconj(prev), q); prev = q; V3 w = {2 * dq.x / dt, 2 * dq.y / dt, 2 * dq.z / dt};
    V3 gm = w * (1 + c.gyroScale) + btrue + V3{rnd() * 0.02f, rnd() * 0.02f, rnd() * 0.02f}; for (float *p : {&gm.x, &gm.y, &gm.z}) *p = clampf(*p, -c.fullScale * 1.2f, c.fullScale * 1.2f);
    V3 acc = qrot(qconj(q), V3{0, 0, 1}) + V3{rnd() * 0.03f, rnd() * 0.03f, rnd() * 0.03f}; ah.gyroFull = c.fullScale - 1.0f; ah.update(gm, acc, dt);
    if (c.compass && i % 10 == 9) { V3 m = qrot(qconj(q), earth) * (1.0f / 40) + V3{rnd() * 0.01f, rnd() * 0.01f, rnd() * 0.01f}; if (c.mirror) m.y = -m.y; if (c.stuck) m = qrot(qconj(qf(0)), earth) * (1.0f / 40); ah.updateMag(m, len(m), 0.02f); }
    Command cm = pl.step(ah.qCorrected(), len(gm - ah.bias), dt, P); cm.throttle = P.hoverThrottle(); droneStep(d, cm, P, dt);
    if (!(d.roll == d.roll) || !(d.pitch == d.pitch) || !(d.pos.z == d.pos.z) || fabsf(d.roll) > 10 || fabsf(d.pitch) > 10) { r.bad = true; break; }
    if (t >= tAfter) { if (!started) { started = true; yaw0 = d.yaw; } r.turned = fmaxf(r.turned, fabsf(d.yaw - yaw0) * 57.3f); r.peak = fmaxf(r.peak, fabsf(d.yawRate) * 57.3f); }
    { Quat e = qmul(ah.q, qconj(q)); float ey = fabsf(wrapPi(2 * atan2f(e.z, e.w))) * 57.3f; if (t > fmaxf(3.0f, tAfter)) r.estErr = fmaxf(r.estErr, ey); }   // the filter's error is judged after tAfter: a wrong compass is allowed to be caught, not to stay
    if (i == (int)(T / dt) - 1) { Drone e = d; e.yaw = 0; V3 th = thrustAxis(e), up = qrot(qconj(q), V3{0, 0, 1}), want = {-up.y * ax.signPitch, up.x * ax.signRoll, up.z}; want = want * (1 / len(want)); r.tiltErr = acosf(clampf(dot(th, want), -1, 1)) * 57.3f; }
  }
  return r;
}
static int fails = 0, total = 0;
static void rep(const char *mode, const char *name, Out r, float maxTurn, float maxEst = 1e9f, bool wantTilt = false, float minTurn = -1) {
  bool ok = !r.bad && r.turned <= maxTurn && r.estErr <= maxEst && (!wantTilt || r.tiltErr < 2.0f) && r.turned >= minTurn; ++total; if (!ok) ++fails;
  printf("%-4s %-64s turned %6.1f (%5.1f deg/s) | filter yaw err %5.1f%s %s\n", mode, name, r.bad ? 999.f : r.turned, r.peak, r.estErr, wantTilt ? (r.tiltErr < 2 ? " thrust ok" : " THRUST OFF") : "", ok ? "ok" : "<-- FAIL");
}
static Out worst(const std::function<Out(int)> &f, int n) { Out w; for (int k = 0; k < n; ++k) { Out r = f(k); w.turned = fmaxf(w.turned, r.turned); w.peak = fmaxf(w.peak, r.peak); w.estErr = fmaxf(w.estErr, r.estErr); w.tiltErr = fmaxf(w.tiltErr, r.tiltErr); w.bad |= r.bad; } return w; }
int main() {
  srand(11);
  for (int unl = 0; unl < 2; ++unl) { const char *M = unl ? "UNL" : "NORM"; Cfg c; c.unl = unl; printf(unl ? "\n===== FREE 360 MODE (no angle limit) =====\n" : "===== NORMAL MODE =====\n");
    rep(M, "1 calm hold 60 s, tremor, gyro bias 0.012 rad/s", sim([](float t) { return qmul(rx(0.03f * sinf(t * 7)), ry(0.03f * sinf(t * 5))); }, 60, 0, c), 6, 3);
    for (float secs : {3.0f, 1.0f, 0.4f}) { char nm[96]; snprintf(nm, sizeof nm, "2 tilt to ~190 deg and back in %.1f s, no twist (6 variants)", 2 * secs);
      rep(M, nm, worst([&](int k) { float a = 0.8f + k * 0.45f, b = 0.4f + (k % 3) * 0.8f; return sim([=](float t) { float u = t < secs ? ss(t / secs) : t < 2 * secs ? 1 - ss((t - secs) / secs) : 0; return fromRv({a * u, b * sinf(3.14f * u) * u, 0}); }, 2 * secs + 5, 2 * secs + 0.3f, c); }, 6), 3, 6); }
    for (float P : {100.f, 130.f}) for (float tw : {40.f, -60.f}) { char nm[160]; snprintf(nm, sizeof nm, "3 twist kept after return, board IS twisted (drone must turn): tipped %.0f, twist %+.0f, back flat, still", P, tw);
      rep(M, nm, sim([=](float t) { float u = t < 1 ? 0 : t < 2 ? t - 1 : t < 6 ? 1 : t < 7 ? 1 - (t - 6) : 0, v = t < 3 ? 0 : t < 4 ? t - 3 : 1; return qmul(rz(tw * D2R * ss(v)), rx(-P * D2R * ss(u))); }, 14, 7.6f, c), 1e9f, 8, false, 20); }
    for (float ret : {6.0f, 1.5f}) { char nm[160]; snprintf(nm, sizeof nm, "4 twist while tipped 130, return flat keeping the twist, %.1f s (drone must turn)", ret);
      rep(M, nm, sim([=](float t) { float u = t < 1 ? 0 : t < 2 ? t - 1 : t < 4.2f ? 1 : t < 4.2f + ret ? 1 - (t - 4.2f) / ret : 0, v = t < 3 ? 0 : t < 4 ? t - 3 : 1; return qmul(rz(40 * D2R * ss(v)), rx(-130 * D2R * ss(u))); }, 4.2f + ret + 6, 4.2f + ret + 1.0f, c), 1e9f, 8, false, 20); }
    for (float lean : {0.f, 15.f, 30.f}) { char nm[96]; snprintf(nm, sizeof nm, "5 one 360 roll, axis leaning %.0f deg, then still", lean);
      rep(M, nm, worst([&](int k) { V3 a = {cosf(k * 0.5f) * cosf(lean * D2R), sinf(k * 0.5f) * cosf(lean * D2R), sinf(lean * D2R)}; return sim([=](float t) { float u = t < 1 ? 0 : t < 2.5f ? (t - 1) / 1.5f : 1; return axisAngle(a, 6.2832f * ss(u)); }, 9, 4.5f, c); }, 4), 3, 6); }
    rep(M, "6 flips 360 forward / backward in 1.2 s, then still", worst([&](int k) { float s = k ? 1.f : -1.f; return sim([=](float t) { float u = t < 1 ? 0 : t < 2.2f ? (t - 1) / 1.2f : 1; return rx(s * 6.2832f * ss(u)); }, 9, 4.5f, c); }, 2), 3, 6, unl);
    rep(M, "7 random 6 s tumble through all poses and back (8 variants)", worst([&](int k) { float a = 2.0f + k * 0.4f, b = 1.5f + (k % 3) * 0.9f, cc = 0.5f + (k % 2); return sim([=](float t) { float T0 = 6, u = t < T0 ? sinf(3.14159f * t / T0) * sinf(3.14159f * t / T0) : 0, ph = 6.2832f * t / T0; return fromRv({a * cosf(ph) * u, b * sinf(ph) * u, cc * sinf(2 * ph) * u}); }, 13, 6.8f, c); }, 8), 3, 6);
    rep(M, "8 spin 4 turns about vertical in 1 s, gyro range 2048 deg/s", sim([](float t) { float u = t < 5 ? 0 : t < 6 ? t - 5 : 1; return rz(8 * 3.14159f * u); }, 15, 9, c), 3, 6);
    { Cfg c2 = c; c2.fullScale = 17.87f; rep(M, "8 spin 4 turns in 1 s, gyro range only 1024 deg/s (clips)", sim([](float t) { float u = t < 5 ? 0 : t < 6 ? t - 5 : 1; return rz(8 * 3.14159f * u); }, 22, 14, c2), 5, 8); }
    { Cfg c2 = c; c2.gyroScale = 0.03f; rep(M, "9 gyro scale error 3 %: turn 150 deg and back, still", sim([](float t) { float u = t < 1 ? 0 : t < 3 ? (t - 1) / 2 : t < 5 ? 1 - (t - 3) / 2 : 0; return rz(150 * D2R * ss(u)); }, 20, 14, c2), 3, 6); }
    for (float P : {45.f, 80.f, 88.f}) { char nm[96]; snprintf(nm, sizeof nm, "10 steering: pitched %.0f then a real 40 deg twist held 2 s (must turn)", P);
      rep(M, nm, sim([=](float t) { float u = t < 1 ? 0 : t < 2 ? t - 1 : 1, v = t < 3 ? 0 : t < 4 ? t - 3 : 1; return qmul(rz(40 * D2R * ss(v)), rx(-P * D2R * ss(u))); }, 6, 3.0f, c), 1e9f, 1e9f, false, 40); }
    // Known limits, on purpose (the filter has no self-shutoff any more): a mirrored compass and a field that does not follow the board are NOT detected. They are listed so the behaviour is visible.
    { Cfg c3 = c; c3.mirror = true; Out r = sim([](float t) { float u = t < 1 ? 0 : t < 2 ? t - 1 : 1; return rz(70 * D2R * ss(u)); }, 45, 30, c3); printf("%-4s %-64s filter yaw err %5.1f (known limit: not detected)\n", M, "11 mirrored compass: turn +70 and hold (informational)", r.estErr); }
    { Cfg c5 = c; c5.stuck = true; Out r = sim([](float t) { float u = t < 1 ? 0 : t < 2 ? t - 1 : 1; return rz(70 * D2R * ss(u)); }, 45, 30, c5); printf("%-4s %-64s filter yaw err %5.1f (known limit: not detected)\n", M, "12 compass not following the turn (informational)", r.estErr); }
    // The compass must never switch itself off: after a corrupted attitude (knocked by 118 deg, the case from the log) it comes back and stays on.
    { Ahrs9 ah; ah.start({0, 0, 1}, V3{0.003f, -0.002f, 0.001f}); const V3 bt = {0.012f, -0.006f, 0.004f}, earth = {cosf(18 * D2R) * 40, 0, -sinf(18 * D2R) * 40}; Quat q = ah.q; float ey = 0; int usedAfter = 0;
      for (int i = 0; i < 40000; ++i) { float t = i * 0.002f; if (i == 5000) ah.q = rotWorldZ(ah.q, 118 * D2R); V3 gm = bt + V3{rnd() * 0.02f, rnd() * 0.02f, rnd() * 0.02f}; ah.update(gm, qrot(qconj(q), V3{0, 0, 1}) + V3{rnd() * 0.03f, rnd() * 0.03f, rnd() * 0.03f}, 0.002f);
        if (i % 10 == 9) { int u0 = ah.used; ah.updateMag(qrot(qconj(q), earth) * (1.0f / 40) + V3{rnd() * 0.01f, rnd() * 0.01f, rnd() * 0.01f}, 1.0f, 0.02f); if (i > 20000) usedAfter += ah.used - u0; }
        Quat e = qmul(ah.q, qconj(q)); if (t > 30) ey = fmaxf(ey, fabsf(wrapPi(2 * atan2f(e.z, e.w))) * 57.3f); }
      ++total; bool ok = ey < 3 && usedAfter > 500; if (!ok) ++fails; printf("%-4s %-64s yaw err after 30 s %.1f deg, compass samples used afterwards %d %s\n", M, "15 attitude knocked by 118 deg, compass never switched off", ey, usedAfter, ok ? "ok" : "<-- FAIL"); }
    { Cfg c4 = c; c4.compass = false; c4.bias = 0.004f; rep(M, "13 NO compass: calm hold 60 s + one 360 roll leaning 15", sim([](float t) { V3 a = {cosf(0.5f) * cosf(15 * D2R), sinf(0.5f) * cosf(15 * D2R), sinf(15 * D2R)}; float u = t < 20 ? 0 : t < 21.5f ? (t - 20) / 1.5f : 1; return axisAngle(a, 6.2832f * ss(u)); }, 60, 24, c4), 3, 8); }
    if (unl) { rep(M, "14 held upside down 3 s: thrust must follow the board", sim([](float t) { return rx(-3.14159f * ss(t - 1)); }, 6, 6, c), 1e9f, 1e9f, true);
      rep(M, "14 held on its edge (90 roll) 3 s: thrust must follow the board", sim([](float t) { return ry(1.5708f * ss(t - 1)); }, 6, 6, c), 1e9f, 1e9f, true); }
  }
  printf("\n%d of %d cases ok\n", total - fails, total); return fails != 0;
}
