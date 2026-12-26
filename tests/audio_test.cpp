// Build/run: g++ -std=c++17 -O1 -Wall -o /tmp/audio_test tests/audio_test.cpp && /tmp/audio_test
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include "../Audio.h"
using namespace au;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static std::vector<int16_t> render(Synth &s, Mix m, float vol, float secs) { std::vector<int16_t> o((int)(secs * s.rate)); for (size_t i = 0; i < o.size(); i += 441) s.render(m, vol, &o[i], (int)std::min<size_t>(441, o.size() - i)); return o; }
static float rms(const std::vector<int16_t> &v, size_t a, size_t b) { double e = 0; for (size_t i = a; i < b; ++i) e += (double)v[i] * v[i]; return (float)sqrt(e / (b - a)) / 32768.0f; }
static float peak(const std::vector<int16_t> &v) { int p = 0; for (auto x : v) p = std::max(p, abs((int)x)); return p / 32768.0f; }
// dominant frequency by zero-crossings of the low-passed signal is unreliable with harmonics, so use a coarse DFT around the expected band
static float dominant(const std::vector<int16_t> &v, size_t a, size_t n, float fmin, float fmax, float rate) {
  float best = 0, bf = 0; for (float f = fmin; f <= fmax; f += 2) { double re = 0, im = 0; for (size_t i = 0; i < n; ++i) { double w = 2 * PI_F * f * (a + i) / rate; re += v[a + i] * cos(w); im += v[a + i] * sin(w); } float m = (float)(re * re + im * im); if (m > best) { best = m; bf = f; } }
  return bf; }
int main() {
  { Synth s; Mix m; auto v = render(s, m, 0.8f, 1.0f); printf("engines off: rms %.5f\n", rms(v, 0, v.size())); CHECK(rms(v, 0, v.size()) < 0.003f, "silent when idle"); }
  { Synth lo, hi; Mix a; a.throttle = 0.3f; a.thrust = 0.15f; Mix b; b.throttle = 0.9f; b.thrust = 0.9f;
    auto v1 = render(lo, a, 0.8f, 1.5f), v2 = render(hi, b, 0.8f, 1.5f); size_t from = (size_t)(0.8f * lo.rate), n = 4410;
    float f1 = dominant(v1, from, n, 60, 400, lo.rate), f2 = dominant(v2, from, n, 60, 400, lo.rate);
    printf("tone at 15%% thrust %.0f Hz, at 90%% thrust %.0f Hz; loudness %.3f -> %.3f\n", f1, f2, rms(v1, from, from + n), rms(v2, from, from + n));
    CHECK(f2 > f1 * 1.8f, "pitch should rise with thrust"); CHECK(rms(v2, from, from + n) > rms(v1, from, from + n) * 1.3f, "louder at high thrust"); }
  { Synth s; Mix m; m.throttle = 0.6f; m.thrust = 0.6f; auto calm = render(s, m, 0.8f, 1.5f); m.speed = 14; auto fast = render(s, m, 0.8f, 1.5f);
    size_t a = (size_t)(0.9f * s.rate), b = a + 4410; printf("wind: rms calm %.3f -> fast %.3f\n", rms(calm, a, b), rms(fast, a, b)); CHECK(rms(fast, a, b) > rms(calm, a, b) * 1.05f, "wind adds level"); }
  { Synth s; Mix m; m.throttle = 0.6f; m.thrust = 0.6f; auto still = render(s, m, 0.8f, 1.2f); m.turn = 1; auto sw = render(s, m, 0.8f, 1.2f);
    size_t a = (size_t)(0.8f * s.rate), b = a + 4410; printf("turn swish: rms %.3f -> %.3f\n", rms(still, a, b), rms(sw, a, b)); CHECK(rms(sw, a, b) > rms(still, a, b), "turn swish"); }
  { Synth s; Mix m; m.throttle = 0.6f; m.thrust = 0.6f; render(s, m, 0.8f, 0.5f); m.crashed = true; auto v = render(s, m, 0.8f, 1.5f);
    float early = rms(v, 0, 4410), late = rms(v, v.size() - 4410, v.size()); printf("crash: first 0.2 s %.3f, last 0.2 s %.3f\n", early, late); CHECK(early > 0.04f && late < 0.01f, "crash thud then silence"); }
  { for (float vol : {0.25f, 0.5f, 1.0f}) { Synth s; Mix m; m.throttle = 1; m.thrust = 1; m.speed = 14; m.turn = 1; m.crashed = false; auto v = render(s, m, vol, 1.5f);
      printf("volume %.2f: peak %.3f rms %.3f\n", vol, peak(v), rms(v, 11025, v.size())); CHECK(peak(v) <= 26000.0f / 32768.0f + 0.01f, "limiter"); }
    Synth a, b; Mix m; m.throttle = 0.7f; m.thrust = 0.7f; auto q = render(a, m, 0.25f, 1.0f), l = render(b, m, 1.0f, 1.0f); CHECK(rms(l, 8000, 20000) > rms(q, 8000, 20000) * 6, "volume range"); }
  { Synth s; Mix m; m.throttle = 0.5f; m.thrust = 0.5f; render(s, m, 0.8f, 0.5f); std::vector<int16_t> o(22050); float maxStep = 0; m.thrust = 0.9f; m.throttle = 0.9f;
    for (size_t i = 0; i < o.size(); i += 441) s.render(m, 0.8f, &o[i], 441); for (size_t i = 1; i < o.size(); ++i) maxStep = fmaxf(maxStep, fabsf((float)(o[i] - o[i - 1])));
    printf("throttle jump: largest sample-to-sample step %.0f of 32768 (no clicks)\n", maxStep); CHECK(maxStep < 9000, "click on throttle change"); }
  printf(fails ? "FAILED %d\n" : "ALL OK\n", fails); return fails != 0; }
