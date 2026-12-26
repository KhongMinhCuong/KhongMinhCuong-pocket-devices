// Build/run: g++ -std=c++17 -O2 -Wall -o /tmp/compass_test tests/compass_test.cpp && /tmp/compass_test
// A simulated magnetometer in a board: Earth's field (north, dip) + a fixed magnet offset (hard iron) + a fixed distortion (soft iron) + noise.
#include <stdio.h>
#include <stdlib.h>
#include "../Compass.h"
using namespace mag;
static int fails = 0; static float g_sign = 1;
#define CHECK(c, ...) do { if (!(c)) { ++fails; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static float rnd() { return rand() / (float)RAND_MAX - 0.5f; }
// attitude: yaw about z (up), then pitch (nose down positive) about y, then roll about x. Returns the world field expressed in the board frame.
static V toBoard(V w, float yaw, float pitch, float roll) {
  // world -> board is the inverse of board -> world; board->world: Rz(yaw) * Ry(pitch) * Rx(roll)  (with nose-down positive pitch)
  float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
  V a = {cy * w.x + sy * w.y, -sy * w.x + cy * w.y, w.z};                 // undo yaw
  V b = {cp * a.x - sp * a.z, a.y, sp * a.x + cp * a.z};                  // undo pitch about y (positive pitch tilts the nose down)
  V c = {b.x, cr * b.y + sr * b.z, -sr * b.y + cr * b.z};                 // undo roll about x
  return c;
}
int main() {
  srand(5);
  const V earth = {32.0f, 0.0f, -38.0f};                                  // microtesla: ~42 uT total, dipping down (northern hemisphere): north = +x of the world
  const V hard = {-18.0f, 9.0f, 24.0f};                                   // a magnet fixed to the board (like the speaker): bigger than half of Earth's field
  const Mat soft = {{{1.10f, 0.06f, 0.00f}, {0.06f, 0.90f, 0.04f}, {0.00f, 0.04f, 1.05f}}};
  auto measure = [&](float yaw, float pitch, float roll, float noise) { V b = toBoard(earth, yaw, pitch, roll); V d = apply(soft, b) + hard; return d + V{rnd() * noise, rnd() * noise, rnd() * noise}; };
  // 1. calibration from a slow tumble through all directions
  Collector col; for (int i = 0; i < 4000; ++i) { float u = rand() / (float)RAND_MAX, v = rand() / (float)RAND_MAX; float yaw = u * 6.2832f - 3.1416f, pitch = acosf(2 * v - 1) - 1.5708f, roll = (rand() / (float)RAND_MAX) * 6.2832f; col.add(measure(yaw, pitch, roll, 0.6f)); }
  Cal cal; bool ok = fit(col.p, col.n, cal);
  CHECK(ok, "the fit should succeed (collected %d points)", col.n);
  printf("collected %d points: offset (%.1f %.1f %.1f) true (%.1f %.1f %.1f)  radius %.1f (true %.1f)  roundness %.3f  coverage %.2f\n", col.n, cal.offset.x, cal.offset.y, cal.offset.z, hard.x, hard.y, hard.z, cal.radius, len(earth), cal.roundness, cal.coverage);
  CHECK(len(cal.offset - hard) < 2.0f, "offset error %.2f uT (the magnet was 31 uT)", len(cal.offset - hard));
  CHECK(cal.roundness < 0.03f, "calibrated cloud is a sphere to within 3%% (got %.3f)", cal.roundness); CHECK(cal.coverage > 0.99f, "all 8 octants were visited");
  CHECK(fabsf(cal.radius - len(earth)) < 3.0f, "field strength recovered to within 3 uT (got %.1f, true %.1f)", cal.radius, len(earth));
  // 2. heading with tilt compensation: for many attitudes, the heading from the calibrated reading equals the true yaw (north = world +x, heading = angle of north seen from the board)
  { float worst = 0; for (int i = 0; i < 400; ++i) { float yaw = (rand() / (float)RAND_MAX) * 6.28f - 3.14f, pitch = (rand() / (float)RAND_MAX - 0.5f) * 1.9f, roll = (rand() / (float)RAND_MAX - 0.5f) * 1.9f;
      V c = calibrate(cal, measure(yaw, pitch, roll, 0.4f)); float h = heading(c, roll, pitch); float err = fabsf(wrapPi(h + yaw)); worst = fmaxf(worst, err); }
    printf("heading error over 400 random attitudes (tilts up to +-55 deg): worst %.1f deg\n", worst * 57.3f); CHECK(worst * 57.3f < 4.0f, "tilt-compensated heading within 4 deg (worst %.1f)", worst * 57.3f);
    // without calibration the same reading is far off
    float w2 = 0; for (int i = 0; i < 100; ++i) { float yaw = (rand() / (float)RAND_MAX) * 6.28f - 3.14f; V raw = measure(yaw, 0, 0, 0); w2 = fmaxf(w2, fabsf(wrapPi(heading(raw, 0, 0) + yaw))); } CHECK(w2 * 57.3f > 20.0f, "uncalibrated heading would be badly wrong (%.0f deg)", w2 * 57.3f); }
  // 2b. axis test: turn the board by a known amount while watching the heading; the sign of the change tells which way the module is mounted
  { float h0 = heading(calibrate(cal, measure(0.0f, 0, 0, 0)), 0, 0), h1 = heading(calibrate(cal, measure(-0.5f, 0, 0, 0)), 0, 0); float dh = wrapPi(h1 - h0);
    // the board's yaw changed by +0.5 (we fed -0.5 as the inverse rotation): the compass heading should change by -0.5 if sign=+1 and +0.5 if sign=-1
    float sgn = dh > 0 ? -1.0f : 1.0f; CHECK(fabsf(fabsf(dh) - 0.5f) < 0.05f, "turning by 0.5 rad changes the heading by %.3f rad", dh); printf("axis test: heading moved %+.2f rad for a +0.5 rad turn -> sign %+.0f\n", dh, sgn); g_sign = sgn; }
  // 3. fusion: a gyro with a bias drifts 0.02 rad/s; the player turns at times; the corrected yaw stays near the truth and the plain gyro does not
  { Fusion f; f.sign = g_sign; float trueYaw = 0.0f, gyro = 0.0f, bias = 0.02f; float dt = 0.01f; float worstFused = 0, worstGyro = 0; f.recenter();
    for (int i = 0; i < 12000; ++i) { float t = i * dt; float rate = (t > 20 && t < 22) ? 0.8f : ((t > 60 && t < 63) ? -0.5f : 0.0f); trueYaw += rate * dt; gyro += (rate + bias) * dt;
      V c = calibrate(cal, measure(-trueYaw, 0.1f * sinf(t * 0.3f), 0.15f * sinf(t * 0.2f), 0.5f)); float h = heading(c, 0.15f * sinf(t * 0.2f), 0.1f * sinf(t * 0.3f));
      float fused = f.update(wrapPi(gyro), h, len(c) / cal.radius, false, rate, dt);
      if (t > 40) { worstFused = fmaxf(worstFused, fabsf(wrapPi(fused - trueYaw))); worstGyro = fmaxf(worstGyro, fabsf(wrapPi(gyro - trueYaw))); } }
    printf("120 s, bias 0.02 rad/s: gyro alone drifts to %.0f deg; with the compass the error stays under %.1f deg (accepted %d, rejected %d)\n", worstGyro * 57.3f, worstFused * 57.3f, f.accepted, f.rejected);
    CHECK(worstGyro * 57.3f > 60, "the plain gyro really drifts (%.0f deg)", worstGyro * 57.3f); CHECK(worstFused * 57.3f < 6.0f, "with the compass the yaw error stays small (%.1f deg)", worstFused * 57.3f); }
  // 4. a disturbance (a steel desk: the field strength jumps 40%) must be ignored, not followed
  { Fusion f; f.sign = g_sign; float gyro = 0, dt = 0.01f; f.recenter(); V c0 = calibrate(cal, measure(0, 0, 0, 0)); for (int i = 0; i < 500; ++i) f.update(0, heading(c0, 0, 0), len(c0) / cal.radius, false, 0, dt);
    float before = f.lag; V bad = c0 * 1.4f; bad.x += 25; for (int i = 0; i < 1000; ++i) f.update(gyro, heading(bad, 0, 0), len(bad) / cal.radius, false, 0, dt);
    CHECK(fabsf(wrapPi(f.lag - before)) < 0.02f, "a 40%% field disturbance is ignored (lag moved %.3f rad)", wrapPi(f.lag - before)); CHECK(f.rejected >= 900, "those samples were rejected (%d)", f.rejected);
    int rej = f.rejected; for (int i = 0; i < 200; ++i) f.update(gyro, heading(c0, 0, 0), len(c0) / cal.radius, true, 0, dt); CHECK(f.rejected == rej + 200, "samples are ignored while the speaker plays"); }
  // 4b. tipped too far: yaw is frozen; back in the safe zone it returns to the recentre reference at once, even though the gyro yaw drifted while tipped
  { Fusion f; f.sign = g_sign; float dt = 0.01f; f.recenter(); V c0 = calibrate(cal, measure(0, 0, 0, 0)); float hd = heading(c0, 0, 0);
    for (int i = 0; i < 500; ++i) f.update(0, hd, len(c0) / cal.radius, false, 0, dt);
    f.hold = true; float held = 0; for (int i = 0; i < 1000; ++i) held = f.update(1.0f + i * 0.001f, 0, 1, false, 0, dt);   // gyro yaw wanders by ~2 rad: the output must not follow
    CHECK(fabsf(held) < 0.02f, "yaw frozen while tipped (%.3f rad)", held);
    f.hold = false; float back = 0; for (int i = 0; i < 100; ++i) back = f.update(2.0f, hd, len(c0) / cal.radius, false, 0, dt);   // 1 s: gyro says 2 rad, compass says the heading is unchanged
    CHECK(fabsf(wrapPi(back)) < 0.05f, "yaw returns to the reference within 1 s of leaving the tipped zone (%.3f rad)", back); }
  // 4c. least-squares fit vs the iterative one on a HAND-LIKE (uneven) coverage of a perfectly rigid module: the old fit reads 10-18 % round, the new one < 2 %
  { float sumOld = 0, sumLS = 0, worstLS = 0; int runs = 6;
    for (int run = 0; run < runs; ++run) { Collector c2; double wx = 0, wy = 0, wz = 0, qw = 1, qx = 0, qy = 0, qz = 0; const double dt = 0.02;
      for (int i = 0; i < 1250; ++i) { wx += (-wx * dt / 0.7) + (rnd() * 3.4) * 2.2 * sqrt(dt); wy += (-wy * dt / 0.7) + (rnd() * 3.4) * 2.2 * sqrt(dt); wz += (-wz * dt / 0.7) + (rnd() * 3.4) * 2.2 * sqrt(dt);
        double a = sqrt(wx * wx + wy * wy + wz * wz) * dt, s = a > 1e-9 ? sin(a / 2) / (a / dt) : 0.5 * dt, dw = cos(a / 2), dx = wx * s, dy = wy * s, dz = wz * s;
        double nw = qw * dw - qx * dx - qy * dy - qz * dz, nx = qw * dx + qx * dw + qy * dz - qz * dy, ny = qw * dy - qx * dz + qy * dw + qz * dx, nz = qw * dz + qx * dy - qy * dx + qz * dw; double nn = sqrt(nw * nw + nx * nx + ny * ny + nz * nz); qw = nw / nn; qx = nx / nn; qy = ny / nn; qz = nz / nn;
        // world -> body: rotate by conj(q); the yaw/pitch/roll helper toBoard is Euler, so rotate the vector directly
        V v = earth; double tx = 2 * (-qy * v.z + qz * v.y), ty = 2 * (-qz * v.x + qx * v.z), tz = 2 * (-qx * v.y + qy * v.x); V body = {(float)(v.x + qw * tx + (-qy * tz + qz * ty)), (float)(v.y + qw * ty + (-qz * tx + qx * tz)), (float)(v.z + qw * tz + (-qx * ty + qy * tx))};
        c2.add(apply(soft, body) + hard + V{rnd() * 0.8f, rnd() * 0.8f, rnd() * 0.8f}); }
      Cal o2, l2; if (fitRobust(c2.p, c2.n, o2)) sumOld += o2.roundness; if (fitLS(c2.p, c2.n, l2)) { sumLS += l2.roundness; worstLS = fmaxf(worstLS, l2.roundness); } else { ++fails; printf("FAIL: least-squares fit failed on a rigid module\n"); } }
    printf("rigid module, hand-like turning (%d runs): iterative fit roundness %.1f %%, least-squares fit %.2f %% (worst %.2f %%)\n", runs, sumOld / runs * 100, sumLS / runs * 100, worstLS * 100);
    CHECK(sumLS / runs < 0.02f, "least-squares fit must read < 2 %% round on a rigid module (%.3f)", sumLS / runs); }
  // 4d. coverage map: a flat spin reaches only the ring of the edge layer (8 cells), a full tumble reaches (nearly) all 26 directions
  { bool cell[27]; auto id = [](V v) { return v; };
    Collector flat; for (int i = 0; i < 2000; ++i) flat.add(measure((rnd() + 0.5f) * 6.2832f, 0, 0, 0.3f));
    int kf = coverage(flat.p, flat.n, id, cell); int ring = 0; for (int i = 0; i < 27; ++i) if (cell[i] && i / 9 == 1) ++ring;
    printf("coverage: flat spin lights %d cells (%d of them in the edge layer); ", kf, ring); CHECK(kf == 8 && ring == 8, "a flat spin must light exactly the 8 cells of the edge layer (got %d, %d)", kf, ring);
    Collector all; for (int i = 0; i < 4000; ++i) { float u = rnd() + 0.5f, v = rnd() + 0.5f; all.add(measure(u * 6.2832f - 3.1416f, acosf(2 * v - 1) - 1.5708f, (rnd() + 0.5f) * 6.2832f, 0.3f)); }
    int ka = coverage(all.p, all.n, id, cell); printf("full tumble lights %d of 26\n", ka); CHECK(ka >= 24, "a full tumble must reach nearly every direction (got %d)", ka); }
  // 5. a flat cloud (board only turned about one axis) must be refused, with a clear reason
  { Collector flat; for (int i = 0; i < 3000; ++i) { float a = (rand() / (float)RAND_MAX) * 6.28f; flat.add(measure(a, 0, 0, 0.3f)); } Cal bad; CHECK(!fit(flat.p, flat.n, bad), "turning the board about one axis only must not produce a calibration"); }
  printf(fails ? "FAILED %d\n" : "ALL OK\n", fails); return fails != 0;
}
