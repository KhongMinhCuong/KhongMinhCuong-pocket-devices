// Build/run: g++ -std=c++17 -O1 -Wall -o /tmp/flight_test tests/flight_test.cpp && /tmp/flight_test
#include <stdio.h>
#include <initializer_list>
#include "../Flight.h"
#include "../Control9.h"
using namespace fl;
static int fails = 0;
static const float K = 2.0f / DroneParams().maxThrustRatio;   // old throttle values assumed max thrust 2x weight: scale them to the same thrust-to-weight

#define CHECK(c, ...) do { if (!(c)) { ++fails; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void run(Drone &d, Command c, const DroneParams &P, float secs) { for (int i = 0; i < (int)(secs * 500); ++i) droneStep(d, c, P, 0.002f); }
int main() {
  DroneParams P;
  { Drone d; Command c; c.throttle = 0.5f * K; run(d, c, P, 5);
    printf("hover throttle 0.50: z=%.3f vz=%.3f (ground, should not lift)\n", d.pos.z, d.vel.z); CHECK(d.pos.z < 0.01f, "lifted at exactly hover"); }
  { Drone d; Command c; c.throttle = 0.7f * K; run(d, c, P, 2);
    printf("throttle 0.70 for 2 s: z=%.2f vz=%.2f airborne=%d\n", d.pos.z, d.vel.z, d.airborne); CHECK(d.pos.z > 1.0f && d.airborne, "no climb"); 
    c.throttle = 0.5f * K; run(d, c, P, 6); printf("then hover: vz=%.3f (drag stops the climb)\n", d.vel.z); CHECK(fabsf(d.vel.z) < 0.3f, "does not settle"); }
  { Drone d; Command c; c.throttle = 0.7f * K; run(d, c, P, 1.5f); c.throttle = 0.5f * K; c.pitch = 15 * D2R; run(d, c, P, 3);   // yaw 0 -> forward is +x
    printf("pitch 15 deg: vx=%.2f vy=%.2f (expect forward +x, ~hover level)\n", d.vel.x, d.vel.y); CHECK(d.vel.x > 1.0f && fabsf(d.vel.y) < 0.2f, "pitch direction"); }
  { Drone d; Command c; c.throttle = 0.7f * K; run(d, c, P, 1.5f); c.throttle = 0.5f * K; c.roll = 15 * D2R; run(d, c, P, 3);
    printf("roll +15 deg: vx=%.2f vy=%.2f (expect to the right = -y at yaw 0)\n", d.vel.x, d.vel.y); CHECK(d.vel.y < -1.0f && fabsf(d.vel.x) < 0.2f, "roll direction"); }
  { Drone d; Command c; c.throttle = 0.7f * K; run(d, c, P, 1.5f); d.yaw = 90 * D2R; c.throttle = 0.5f * K; c.pitch = 15 * D2R; run(d, c, P, 3);
    printf("pitch 15 deg facing +y: vx=%.2f vy=%.2f\n", d.vel.x, d.vel.y); CHECK(d.vel.y > 1.0f && fabsf(d.vel.x) < 0.3f, "yaw frame"); }
  { Drone d; Command c; c.throttle = 0.7f * K; run(d, c, P, 1.2f); c.throttle = 0.0f * K; run(d, c, P, 4);
    printf("power cut at height: crashed=%d impact\n", d.crashed); CHECK(d.crashed, "free fall should crash"); }
  { Drone d; Command c; c.throttle = 0.65f * K; run(d, c, P, 2); c.throttle = 0.40f * K; run(d, c, P, 6);
    printf("gentle descent: crashed=%d z=%.2f vz=%.2f\n", d.crashed, d.pos.z, d.vel.z); CHECK(!d.crashed, "gentle landing crashed"); }
  { // attitude loop step response: overshoot and settling
    Drone d; Command c; c.throttle = 0.7f * K; run(d, c, P, 1.0f); c.pitch = 20 * D2R; float peak = 0; for (int i = 0; i < 1000; ++i) { droneStep(d, c, P, 0.002f); peak = fmaxf(peak, d.pitch); }
    printf("attitude step 20 deg: peak %.1f deg (overshoot %.1f%%)\n", peak / D2R, (peak / (20 * D2R) - 1) * 100); CHECK(peak < 23 * D2R, "too much overshoot"); }
  { // dead band
    CHECK(deadband(3 * D2R, 5 * D2R, 40 * D2R, 35 * D2R) == 0, "inside band should be 0");
    float v = deadband(40 * D2R, 5 * D2R, 40 * D2R, 35 * D2R); CHECK(fabsf(v - 35 * D2R) < 1e-4f, "full deflection");
    float lo = deadband(-5.5f * D2R, 5 * D2R, 40 * D2R, 35 * D2R); CHECK(lo < 0 && fabsf(lo) < 1 * D2R, "soft start %.2f", lo / D2R); }
  { // yaw must stay put while the pilot only tilts: pure tilts about any axis at any depth read exactly zero
    Axes ax; ax.signYaw = 1; float worst = 0;
    for (float deg : {20.f, 45.f, 62.f, 80.f}) for (float ang = 0; ang < 360; ang += 15) {
      float h = 0.5f * deg * D2R, s = sinf(h); Quat q = {cosf(h), s * cosf(ang * D2R), s * sinf(ang * D2R), 0};
      worst = fmaxf(worst, fabsf(boardAttitude(q, Quat(), ax, 0).yaw)); }
    printf("pure tilts (20..80 deg, every axis): worst yaw reading %.4f deg\n", worst / D2R); CHECK(worst < 0.05f * D2R, "tilt leaks into yaw"); }
  { // smoothing: command follower never overshoots, and expo softens the centre
    Smooth2 s; float peak = 0; for (int i = 0; i < 1500; ++i) { s.update(1.0f, 0.002f, 11); peak = fmaxf(peak, s.x); }
    printf("smooth follower: peak %.4f (no overshoot), settled %.3f\n", peak, s.x); CHECK(peak < 1.002f && s.x > 0.99f, "smooth2");
    float lin = deadband(15 * D2R, 6 * D2R, 40 * D2R, 35 * D2R), ex = deadband(15 * D2R, 6 * D2R, 40 * D2R, 35 * D2R, 1.6f);
    printf("15 deg tilt: linear %.1f deg, expo %.1f deg\n", lin / D2R, ex / D2R); CHECK(ex < lin * 0.6f, "expo"); }
  { // yaw rate lags the command smoothly instead of jumping
    Drone d; DroneParams P; Command c; c.throttle = 0.7f * K; run(d, c, P, 1.0f); c.yawRate = 100 * D2R; droneStep(d, c, P, 0.002f);
    printf("yaw rate after one step of a 100 dps command: %.2f dps\n", d.yawRate / D2R); CHECK(d.yawRate < 3 * D2R, "yaw lag"); }
  { // real-map terrain: a synthetic 64x64 grid with a hill; the drone must not pass through it and must land on its slope
    static int16_t grid[64 * 64]; for (int j = 0; j < 64; ++j) for (int i = 0; i < 64; ++i) { float x = (i - 32) * 20.0f, y = (j - 32) * 20.0f; grid[j * 64 + i] = (int16_t)(120 * expf(-(x * x + y * y) / (2 * 150.0f * 150.0f))); }
    realGrid().h = grid; realGrid().n = 64; realGrid().half = 630;
    CHECK(fabsf(terrainH(0, 0) - 120) < 3, "hill top height %.1f", terrainH(0, 0)); CHECK(terrainH(600, 600) < 1, "far corner");
    Drone d; DroneParams P; Command c; d.pos = {-400, 0, 20}; d.airborne = true; c.throttle = 0.45f * K; c.pitch = 25 * D2R; float minClear = 1e9f;
    for (int i = 0; i < 20000 && !d.crashed; ++i) { droneStep(d, c, P, 0.002f); minClear = fminf(minClear, d.pos.z - terrainH(d.pos.x, d.pos.y)); }
    printf("real grid: flew towards a 120 m hill, min clearance %.2f m, crashed=%d, ended at (%.0f, %.0f, %.0f)\n", minClear, d.crashed, d.pos.x, d.pos.y, d.pos.z); CHECK(minClear >= -0.01f, "went through the real hill");
    realGrid().h = nullptr; }
  { // pitch reaches 55 deg while roll stays at 35; faster forward flight, same hover physics
    Drone d; DroneParams P; Command c; c.throttle = 0.7f * K; run(d, c, P, 1.5f); c.throttle = 0.5f * K / cosf(55 * D2R); c.pitch = 85 * D2R; c.roll = 85 * D2R; run(d, c, P, 3);
    printf("commanded 85/85 deg: pitch %.1f roll %.1f (limits 70 / 55)\n", d.pitch / D2R, d.roll / D2R); CHECK(d.pitch > 68 * D2R && d.pitch < 71 * D2R && d.roll > 53 * D2R && d.roll < 56 * D2R, "limits");
    // hold altitude at each lean: hover needs thrust 0.5/cos(lean), so compare the speeds reached at that throttle
    auto cruise = [&](float deg) { Drone e; Command k; k.throttle = 0.7f * K; run(e, k, P, 1.5f); k.throttle = fminf(1.0f, 0.5f * K / cosf(deg * D2R) + 0.03f * K); k.pitch = deg * D2R; run(e, k, P, 5); return e; };
    Drone e35 = cruise(35), e55 = cruise(55), e70 = cruise(70);
    printf("level-flight cruise: 35 deg -> %.1f m/s (alt %.1f), 55 deg -> %.1f m/s (alt %.1f), 70 deg -> %.1f m/s (alt %.1f, crashed=%d)\n", len(e35.vel), e35.pos.z, len(e55.vel), e55.pos.z, len(e70.vel), e70.pos.z, e70.crashed);
    CHECK(len(e55.vel) > len(e35.vel) * 1.25f && !e55.crashed && e55.pos.z > 1.0f, "55 deg should cruise faster");
    CHECK(len(e70.vel) > len(e55.vel) * 1.15f && !e70.crashed, "70 deg should cruise faster still"); }
  { // deep lean landing is not a crash
    Drone d; DroneParams P; Command c; d.pos = {0, 0, 1.5f}; d.airborne = true; c.throttle = 0.35f * K; c.pitch = 55 * D2R; for (int i = 0; i < 5000 && !d.crashed; ++i) droneStep(d, c, P, 0.002f);
    printf("settling at 55 deg lean near ground: crashed=%d\n", d.crashed); CHECK(!d.crashed || d.vel.z < -P.crashSpeed, "deep-lean landing"); }
  { // terrain: flat pad, mountains elsewhere
    CHECK(terrainH(0, 0) == 0 && fabsf(terrainH(15, -10)) < 0.05f, "pad not flat");
    float lo = 1e9f, hi = -1e9f; for (float x = -2500; x <= 2500; x += 20) for (float y = -2500; y <= 2500; y += 20) { float h = terrainH(x, y); lo = fminf(lo, h); hi = fmaxf(hi, h); }
    printf("terrain %.0f..%.0f m\n", lo, hi); CHECK(hi > 400, "no mountains"); }
  { // fly over a hill at constant throttle: the drone gets lifted by the ground, never goes through it
    Drone d; DroneParams P; Command c; d.pos = {30, 0, 4}; d.airborne = true; c.throttle = 0.5f * K; c.pitch = 12 * D2R; float minClear = 1e9f;
    for (int i = 0; i < 20000; ++i) { droneStep(d, c, P, 0.002f); if (!d.crashed) minClear = fminf(minClear, d.pos.z - terrainH(d.pos.x, d.pos.y)); }
    printf("flew %.0f m over hills: min clearance %.2f m, crashed=%d\n", d.pos.x - 30, minClear, d.crashed); CHECK(minClear >= -0.001f, "went through the ground"); }
  { // gentle landing on a slope must not crash; straight into a hill at speed must
    Drone d; DroneParams P; Command c; d.pos = {52, 30, terrainH(52, 30) + 12}; d.airborne = true; c.throttle = 0.45f * K;
    for (int i = 0; i < 20000 && !d.crashed; ++i) droneStep(d, c, P, 0.002f);
    printf("slow descent onto a slope: crashed=%d z=%.2f ground=%.2f\n", d.crashed, d.pos.z, terrainH(d.pos.x, d.pos.y)); CHECK(!d.crashed, "soft landing on slope crashed");
    Drone e; e.pos = {-60, 0, terrainH(-60, 0) + 1.0f}; e.vel = {0, 0, -9}; e.airborne = true; c.throttle = 0.3f * K; for (int i = 0; i < 2000 && !e.crashed; ++i) droneStep(e, c, P, 0.002f);
    CHECK(e.crashed, "fast impact should crash"); printf("fast impact: crashed=%d\n", e.crashed); }
  { // throttle gesture
    ThrottleGesture g; float thr = 0.0f; uint32_t t = 0;
    auto press = [&](uint32_t ms) { for (uint32_t k = 0; k < ms; k += 5) { thr += g.update(true, t); t += 5; } };
    auto release = [&](uint32_t ms) { for (uint32_t k = 0; k < ms; k += 5) { thr += g.update(false, t); t += 5; } };
    release(100); press(100); release(600); printf("single tap: throttle %.3f (one step = 1%%)\n", thr); CHECK(fabsf(thr - 0.01f) < 1e-4f, "tap step is 1%%");
    thr = 0; ThrottleGesture g2 = g; (void)g2;
    press(1500); release(100); printf("hold 1.5 s: throttle %.3f (raising)\n", thr); CHECK(thr > 0.3f, "hold raise");
    float before = thr; release(800); press(120); release(120); press(1000); release(100);
    printf("tap + hold 1 s: throttle %.3f -> %.3f (lowering)\n", before, thr); CHECK(thr < before - 0.15f, "tap+hold lower"); }
  { // board attitude (replaces the old Orient-based checks): conventions of boardAttitude on top of the new Ahrs9, and no yaw leak from pure tilts
    Axes ax; ax.signYaw = 1; ax.signRoll = 1; Ahrs9 ah; ah.start({0.01f, -0.005f, 1.0f}, V3{}); Quat ref = ah.q; BoardAtt b0 = boardAttitude(ah.q, ref, ax, 0);
    CHECK(fabsf(b0.roll) < 0.01f && fabsf(b0.pitch) < 0.01f && fabsf(b0.yaw) < 0.01f, "calibration pose reads level with zero yaw");
    float th = 20 * D2R; auto att = [&](V3 acc) { Ahrs9 t; t.start(acc, V3{}); for (int i = 0; i < 3000; ++i) t.update(V3{}, acc * (1 / len(acc)), 0.002f); return boardAttitude(t.q, ref, ax, 0); };
    BoardAtt nd = att({0, -sinf(th), cosf(th)}), td = att({0, sinf(th), cosf(th)}), rd = att({-sinf(th), 0, cosf(th)}), ld = att({sinf(th), 0, cosf(th)});
    printf("nose edge down: pitch %.1f | tail edge down: pitch %.1f | right edge down: roll %.1f | left edge down: roll %.1f\n", nd.pitch / D2R, td.pitch / D2R, rd.roll / D2R, ld.roll / D2R);
    CHECK(nd.pitch > 19 * D2R && td.pitch < -19 * D2R, "pitch: nose down flies forward"); CHECK(rd.roll > 19 * D2R && ld.roll < -19 * D2R, "roll: right edge down banks right");
    float worst = 0; for (float deg : {20.f, 45.f, 62.f, 80.f}) for (float ang = 0; ang < 360; ang += 15) { float h = 0.5f * deg * D2R, s = sinf(h); Quat q = {cosf(h), s * cosf(ang * D2R), s * sinf(ang * D2R), 0}; worst = fmaxf(worst, fabsf(boardAttitude(q, Quat(), ax, 0).yaw)); }
    printf("pure tilts (20..80 deg, every axis): worst yaw reading %.4f deg\n", worst / D2R); CHECK(worst < 0.05f * D2R, "tilt leaks into yaw");
    Ahrs9 y; y.start({0, 0, 1}, V3{}); Quat r3 = y.q; for (int i = 0; i < 1000; ++i) y.update({0, 0, 40 * D2R}, {0, 0, 1}, 0.001f);
    BoardAtt b3 = boardAttitude(y.q, r3, ax, 0); printf("gyro +z (counter-clockwise from above) -> yaw %+.1f\n", b3.yaw / D2R); CHECK(b3.yaw > 39 * D2R, "counter-clockwise from above is positive yaw"); ax.signYaw = -1; b3 = boardAttitude(y.q, r3, ax, 0); CHECK(b3.yaw < -39 * D2R, "yaw flips with signYaw"); }
  { // unlimited angles: thrust axis follows the board's up vector through 90 / 180 deg, no jump
    Axes ax; Ahrs9 ah; ah.start({0, 0, 1}, V3{}); Quat ref = ah.q; float worstMiss = 0, worstJump = 0, pr = 0, rr = 0; bool first = true;
    for (int k = 0; k <= 720; ++k) { float a = k * 0.5f * D2R; Quat qp = {cosf(a / 2), sinf(a / 2), 0, 0}, qr = {cosf(10 * D2R), 0, sinf(10 * D2R), 0}, q = qmul(ref, qmul(qp, qr)); float r, p; unlimitedAngles(q, ref, ax, r, p);
      Drone dd; dd.roll = r; dd.pitch = p; V3 th = thrustAxis(dd), up = qrot(qconj(qmul(qconj(ref), q)), V3{0, 0, 1}), want = {-up.y * ax.signPitch, up.x * ax.signRoll, up.z}; want = want * (1 / len(want)); worstMiss = fmaxf(worstMiss, len(th - want));
      if (!first) worstJump = fmaxf(worstJump, fmaxf(fabsf(wrapPi(p - pr)), fabsf(wrapPi(r - rr)))); first = false; pr = p; rr = r; }
    printf("unlimited angles: thrust misses the board up vector by %.4f; biggest step per 0.5 deg of turning %.2f deg\n", worstMiss, worstJump * 57.3f); CHECK(worstMiss < 0.001f, "thrust follows the board"); CHECK(worstJump < 3 * D2R, "no jump through 90 / 180"); }
  printf(fails ? "FAILED %d\n" : "ALL OK\n", fails); return fails != 0; }
