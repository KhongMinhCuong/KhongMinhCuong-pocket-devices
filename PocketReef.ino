#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <math.h>

// Goc: https://github.com/gmchenn-sys/pocket-reef (MIT)
// Da doi chan cho Waveshare ESP32-S3-LCD-1.54
#define LCD_SCK  38
#define LCD_MOSI 39
#define LCD_CS   21
#define LCD_DC   45
#define LCD_RST  40
#define LCD_BL   46
struct Bounds;
struct Wander;
constexpr int W = 240, H = 240;
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
constexpr uint16_t EYE_INK = rgb(226, 217, 139);
constexpr uint16_t FIN_INK = rgb(195, 222, 214);
Adafruit_ST7789 screen(&SPI, LCD_CS, LCD_DC, LCD_RST);
GFXcanvas16 canvas(W, H);

struct Fish {
  float x, y, speed, phase;
  int direction;
  uint8_t scale;
  uint16_t color;
  uint32_t nextSpit;
  uint8_t burstRemaining;
};
Fish fish[] = {
  { 12, 145, 17, 0.1f,  1, 2, rgb(169, 220, 215), 0, 0},
  {116,  70, 15, 4.8f, -1, 1, rgb(208, 197, 232), 0, 0}
};
struct Bubble { float x, y, speed, phase; uint8_t radius; };
Bubble bubbles[3];
struct MouthBubble { float x, y, vx, speed, age, phase; bool active; };
MouthBubble mouthBubbles[24] = {};
uint32_t emittedBubbles = 0;
uint32_t lastFrame = 0, lastLog = 0, frames = 0;
struct Wander { float x, y, vx, vy, tx, ty; uint32_t next; int direction; };
Wander swimmers[3] = {};
float faceMain[3] = {1, -1, 1};
uint32_t avoidedMoves = 0, edgePasses = 0;
float crabX = 178, crabY = 220;
int crabDirection = -1;
float crabSpeed = 20;
uint32_t nextCrabChoice = 0;
bool canMove(int i, float x, float y);
bool statusLog = false;  // LOG command toggles the 5 s status line
bool feedCommand(const String &c);
bool clockWantsSta(); void clockStaBegin(); String clockJson();
bool clockSetWifi(const String &s, const String &p); bool clockSetCity(int i);
void menuTick(uint32_t now);
String speciesJson();
int speciesIndex(const String &id);
int critterTransfer(int kind, bool toPhone, const String &op, uint32_t delayMs);
extern uint32_t lastCrossMs;
#include "PhoneControl.h"
#include "Feed.h"
#include "Clock.h"
#include "GameLink.h"
#include "GamePage.h"
#include "OtaUpdate.h"
#include "Menu.h"
struct Bounds { float left, right, top, bottom; };
Bounds swimBounds(int i, float x, float y) {
  return i < 2 ? Bounds{x, x + (i == 0 ? 84 : 42), y - 10, y + (i == 0 ? 27 : 19)}
               : Bounds{x - 18, x + 18, y - 17, y + 17};
}
bool swimOverlap(int i, float x, float y, int j, float ox, float oy) {
  Bounds a = swimBounds(i, x, y), b = swimBounds(j, ox, oy);
  if (a.right < 0 || a.left >= W || b.right < 0 || b.left >= W) return false;
  constexpr float gap = 6;
  return a.left < b.right + gap && a.right + gap > b.left &&
         a.top < b.bottom + gap && a.bottom + gap > b.top;
}
bool bodiesOverlap(Bounds a, Bounds b, float gap = 6) {
  if (a.right < 0 || a.left >= W || b.right < 0 || b.left >= W) return false;
  return a.left < b.right + gap && a.right + gap > b.left &&
         a.top < b.bottom + gap && a.bottom + gap > b.top;
}
Bounds crabBounds(float x) { return {x - 1, x + 37, crabY, crabY+15}; }
bool bottomRoom(Bounds body) {
  if(seamBlocks(3,body.left+1,body.top))return false;
  for (int j = 0; j < 3; ++j)
    if (fishVisible(j) && bodiesOverlap(body, swimBounds(j, swimmers[j].x, swimmers[j].y))) return false;
  return true;
}
void updateBottom(float dt, float t) {
  if (!fishInTank(3) || seamControlled(3)) return;
  uint32_t now = (uint32_t)(t * 1000);
  huntCrab(now);
  if (!nextCrabChoice || (int32_t)(now - nextCrabChoice) >= 0) {
    crabSpeed = random(18, 29);
    if (nextCrabChoice && crabX > 8 && crabX + 38 < W - 8 && random(0, 3) == 0) crabDirection = -crabDirection;
    nextCrabChoice = now + random(3500, 8000);
  }
  float cy=fminf(220,crabY+16*dt);
  if(bottomRoom({crabX-1,crabX+37,cy,cy+15}))crabY=cy;
  float cx = crabX + crabDirection * crabSpeed * dt;
  if (finishAtEdge(3, cx)) return;
  if (cx > W + 6) cx = -44;
  if (cx < -44) cx = W + 6;
  if (bottomRoom(crabBounds(cx))) crabX = cx;
  else crabDirection = -crabDirection;
}
bool canMove(int i, float x, float y) {
  if(seamBlocks(i,x,y))return false;
  Bounds body = swimBounds(i, x, y);
  if (fishVisible(3) && bodiesOverlap(body, crabBounds(crabX))) return false;
  for (int j = 0; j < 3; ++j) {
    if (j != i && fishVisible(j) && swimOverlap(i, x, y, j, swimmers[j].x, swimmers[j].y)) return false;
  }
  return true;
}
void updateSwimmers(float dt, uint32_t now) {
  const float speeds[] = {sizeSpeed(84), sizeSpeed(42), sizeSpeed(36)};  // smaller = faster
  float desiredY[3] = {};
  for (int i = 0; i < 3; ++i) {
    if (!fishInTank(i) || seamControlled(i)) continue;
    Wander &m = swimmers[i];
    if (!m.direction) m.direction = 1;
    huntSwimmer(i, m, now, speeds[i]);
    if (!m.next || (int32_t)(now - m.next) >= 0) {
      int bodyWidth = i == 0 ? 84 : i == 1 ? 42 : 36;
      if (m.next && m.x > 8 && m.x + bodyWidth < W - 8 && random(0, 3) == 0) m.direction = -m.direction;
      m.vx = speeds[i] * (0.85f + random(0, 31) / 100.0f);
      float targetY = random(i < 2 ? 24 : 28, i < 2 ? 183 : 203);
      // Vary depth freely around a preferred composition: small above, large below.
      if (i == 0) targetY = targetY * 0.4f + 145 * 0.6f;
      if (i == 1) targetY = targetY * 0.4f + 70 * 0.6f;
      m.ty = targetY;
      m.next = now + random(4500, 10000);
    }
    desiredY[i] = hunting[i] ? fmaxf(-40, fminf(40, (m.ty - m.y) * 2.0f)) : fmaxf(-8, fminf(8, (m.ty - m.y) * 0.35f));
    if (!hunting[i]) desiredY[i] += critterPushY(i < 2 ? m.x + (i == 0 ? 42 : 21) : m.x, i < 2 ? m.y + 8 : m.y);
  }
  // Predict approaching bodies, including the full tail and wave envelope.
  // Separate vertically early; keep horizontal motion only while there is room.
  for (int i = 0; i < 3; ++i) for (int j = i + 1; j < 3; ++j) {
    if (!fishInTank(i) || !fishInTank(j) || seamControlled(i) || seamControlled(j)) continue;
    Wander &a = swimmers[i], &b = swimmers[j];
    Bounds ba = swimBounds(i, a.x, a.y), bb = swimBounds(j, b.x, b.y);
    bool closeX = ba.left < bb.right + 52 && ba.right + 52 > bb.left;
    float centerA = a.y + (i < 2 ? 8.5f : 0), centerB = b.y + (j < 2 ? 8.5f : 0);
    float delta = centerB - centerA;
    if (closeX && fabsf(delta) < 57) {
      float sign = delta >= 0 ? 1.0f : -1.0f;
      float push = (57 - fabsf(delta)) * 0.6f;
      desiredY[i] -= sign * push;
      desiredY[j] += sign * push;
    }
  }
  for (int i = 0; i < 3; ++i) {
    if (!fishInTank(i) || seamControlled(i)) continue;
    Wander &m = swimmers[i];
    float blend = 1.0f - expf(-dt * (hunting[i] ? 6 : 2));
    float target = hunting[i] ? desiredY[i] : fmaxf(-13, fminf(13, desiredY[i]));
    m.vy += (target - m.vy) * blend;
    float y = fmaxf(i < 2 ? 24 : 28, fminf(fmaxf(i < 2 ? 182 : 202,m.y), m.y + m.vy * dt));
    if (canMove(i, m.x, y)) m.y = y;
    else { m.vy = 0; avoidedMoves++; }
    int extent = i < 2 ? (i == 0 ? 84 : 42) : 18;
    int rightExtent = i < 2 ? 0 : 18;
    float turn = 3.0f * dt;
    faceMain[i] += fmaxf(-turn, fminf(turn, (i < 2 ? m.direction : 1) - faceMain[i]));
    float x = m.x + (i < 2 ? faceMain[i] : m.direction) * (m.vx > 0 ? m.vx : speeds[i]) * dt;
    if (finishAtEdge(i, x)) continue;
    bool wrapped = false;
    if (m.direction > 0 && x > W + rightExtent + 5) { x = -extent - 5; wrapped = true; }
    if (m.direction < 0 && x < -extent - 5) { x = W + rightExtent + 5; wrapped = true; }
    if (canMove(i, x, m.y)) { m.x = x; if (wrapped) edgePasses++; }
    else avoidedMoves++;
  }
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // never block a frame when no host is reading the port
#endif
  delay(400);
  Serial.println("REEF_LINK_STABLE_V30 boot: large fish below, small fish above, simple octopus, white crab; fish, octopus and crab bubbles; avoidance and wrap");
  SPI.begin(LCD_SCK, -1, LCD_MOSI, LCD_CS);
  screen.init(W, H, SPI_MODE0);
  screen.setSPISpeed(80000000);
  screen.setRotation(2);  // neu hinh bi nguoc, doi 2 thanh 0
  screen.fillScreen(ST77XX_BLACK);
  ledcAttach(LCD_BL, 5000, 8);
  ledcWrite(LCD_BL, 255);
  if (!canvas.getBuffer()) {
    Serial.println("REEF_LINK_STABLE_V30 framebuffer allocation failed");
    screen.setTextColor(ST77XX_WHITE);
    screen.setCursor(10, 30);
    screen.print("Framebuffer error");
    while (true) delay(1000);
  }
  canvas.setTextWrap(false);
  for (auto &b : bubbles) {
    b = {(float)random(10, 231), (float)random(12, 221),
         (float)random(9, 19), random(0, 628) / 100.0f, (uint8_t)random(1, 3)};
  }
  swimmers[0].x = fish[0].x; swimmers[0].y = fish[0].y; swimmers[0].direction = 1;
  swimmers[1].x = fish[1].x; swimmers[1].y = fish[1].y; swimmers[1].direction = -1;
  swimmers[2].x = 113; swimmers[2].y = 204;
  lastFrame = millis();
  fish[0].nextSpit = lastFrame + 900;
  fish[1].nextSpit = lastFrame + 2200;
  phoneSetup();
  buttonsInit();
  feedSetup();
  loadSettings();
  clockInit();
  critterInit();
}

void drawPlants(float t) {
  const int roots[] = {15, 32, 62, 164, 199, 220};
  for (int i = 0; i < 6; ++i) {
    int height = 46 + (i * 17) % 44;
    int px = roots[i], py = 228;
    for (int h = 3; h <= height; h += 3) {
      float sway = sinf(h * 0.24f + t * 1.1f + i) * (0.7f + h * 0.035f);
      int x = roots[i] + (int)sway, y = 228 - h;
      canvas.drawLine(px, py, x, y, i % 3 ? rgb(45, 94, 76) : rgb(39, 76, 72));
      if (h % 12 == 0) canvas.drawLine(x, y, x + ((h / 12) % 2 ? 3 : -3), y - 4, rgb(45, 94, 76));
      px = x; py = y;
    }
  }
  for (int i = 0; i < 36; ++i)
    canvas.drawPixel((i * 37 + 11) % W, 229 + (i * 7) % 10, i % 3 ? 0x2104 : 0x4208);
}

void drawOctopus(float t) {
  int cx = (int)swimmers[2].x;
  int cy = (int)(swimmers[2].y + sinf(t * 1.1f) * 2);
  float g = growFactor(mainAteAt[2], millis()), ay = cy + 12;  // scale about the arm tips
  auto X = [&](float v) { return (int)roundf(cx + (v - cx) * g); };
  auto Y = [&](float v) { return (int)roundf(ay + (v - ay) * g); };
  // A few character strokes, with no mascot face or filled body.
  const char *top = " ___ ", *mid = "(~~~)";
  for (int c = 0; c < 5; ++c) {
    drawGlyphScaled(top[c], cx - 15 + c * 6 * g, Y(cy - 12), g, rgb(144, 203, 212));
    drawGlyphScaled(mid[c], cx - 15 + c * 6 * g, Y(cy - 4), g, rgb(144, 203, 212));
  }
  for (int arm = 0; arm < 4; ++arm) {
    int root = cx - 9 + arm * 6;
    int px = X(root), py = Y(cy + 4);
    for (int seg = 1; seg <= 4; ++seg) {
      int x = root + (int)(sinf(t * 2.2f - seg * 0.7f + arm) * seg * 0.45f);
      int y = cy + 4 + seg * 2;
      canvas.drawLine(px, py, X(x), Y(y), rgb(196, 221, 218));
      px = X(x); py = Y(y);
    }
  }
}

void creatureBubbles(uint32_t now, float t) {
  static uint32_t nextOctopus = 2700, nextCrab = 1400;
  static uint8_t crabBurst = 0;
  bool crab = (int32_t)(now - nextCrab) >= 0;
  bool octopus = (int32_t)(now - nextOctopus) >= 0;
  for (int kind = 0; kind < 2; ++kind) {
    if (!(kind == 0 ? crab : octopus) || !fishInTank(kind == 0 ? 3 : 2)) continue;
    float x = kind == 0 ? crabX + 17 : swimmers[2].x + 16;
    float y = kind == 0 ? crabY+4 : swimmers[2].y + sinf(t * 1.1f) * 2 - 1;
    bool visible = x > 5 && x < W - 5;
    if (visible) for (auto &b : mouthBubbles) {
      if (b.active) continue;
      b = {x, y, 2.0f, (float)random(18, 25), 0, t + kind, true};
      emittedBubbles++;
      break;
    }
    if (kind == 0) {
      if (visible) { crabBurst = (crabBurst + 1) % 2; nextCrab = now + (crabBurst ? 500 : random(4000, 6500)); }
      else nextCrab = now + 800;
    } else nextOctopus = now + (visible ? random(6000, 9500) : 800);
  }
}

void drawCrab(float t) {
  int x = (int)crabX;
  int y = (int)crabY;
  float g = growFactor(mainAteAt[3], millis()), ax = x + 18, ay = y + 15;  // scale about bottom centre
  auto X = [&](float v) { return (int)roundf(ax + (v - ax) * g); };
  auto Y = [&](float v) { return (int)roundf(ay + (v - ay) * g); };
  const char *claws = sinf(t * 4.5f) > 0 ? "Y(oo)Y" : ">(oo)<";
  for (int c = 0; c < 6; ++c) drawGlyphScaled(claws[c], X(x + c * 6), Y(y), g, ST77XX_WHITE);
  // Six tiny angled legs, with alternating sideways steps.
  for (int leg = 0; leg < 3; ++leg) {
    int step = sinf(t * 6 + leg * 2) > 0 ? 1 : -1;
    int root = x + 9 + leg * 6;
    canvas.drawLine(X(root), Y(y + 8), X(root - 3 + step), Y(y + 12), ST77XX_WHITE);
    canvas.drawLine(X(root + 2), Y(y + 8), X(root + 4 + step), Y(y + 13), ST77XX_WHITE);
  }
}

// Compass test app: tilt-compensated bearing of the board's nose, clockwise from magnetic north like a phone compass. Hold the board flat beside the phone and compare.
// Draws what the calibration has collected so far: 3 layers of 3 x 3 cells = the 26 directions the field can point in, seen from the board. A lit cell has at least one point. x is the board's
// right-left (screen), y its top-bottom, z its thickness: layer "screen up" (+z), "edge" (z ~ 0: the ring you get by spinning flat) and "screen down" (-z).
void drawCoverage(int x0, int y0) {
  bool cell[27]; auto toBoard = [](mag::V v) { mag::V m = magMap(v); return m; };
  int k = mag::coverage(magCol.p, magCol.n, toBoard, cell);
  const char *name[3] = {"screen DOWN", "edge ring", "screen UP"}; const int cs = 11;
  for (int layer = 0; layer < 3; ++layer) { int bx = x0 + layer * 58;
    canvas.setTextSize(1); canvas.setTextColor(rgb(150, 180, 185)); canvas.setCursor(bx, y0 - 10); canvas.print(name[layer]);
    for (int row = 0; row < 3; ++row) for (int col = 0; col < 3; ++col) { int id = col + 3 * (2 - row) + 9 * layer;   // top of the screen = +y
      int px = bx + col * (cs + 2), py = y0 + row * (cs + 2);
      if (id == 13) { canvas.drawRect(px, py, cs, cs, rgb(40, 55, 60)); continue; }
      if (cell[id]) { canvas.fillRect(px, py, cs, cs, rgb(60, 200, 110)); canvas.drawLine(px + 2, py + 5, px + 4, py + 8, rgb(8, 18, 28)); canvas.drawLine(px + 4, py + 8, px + 9, py + 2, rgb(8, 18, 28)); }
      else canvas.drawRect(px, py, cs, cs, rgb(150, 90, 80)); } }
  canvas.setTextSize(1); canvas.setTextColor(k >= 24 ? rgb(120, 230, 160) : rgb(255, 180, 80)); canvas.setCursor(x0, y0 + 3 * (cs + 2) + 4); canvas.printf("%d of 26 directions  (%d points kept)", k, magCol.n);
  if (k < 24) { canvas.setTextColor(rgb(255, 180, 80)); canvas.setCursor(x0, y0 + 3 * (cs + 2) + 16);
    // say which layer is poorest, so the next move is obvious
    int cnt[3] = {0, 0, 0}; for (int i = 0; i < 27; ++i) if (cell[i]) ++cnt[i / 9]; int worst = cnt[0] <= cnt[2] ? 0 : 2; if (cnt[1] < cnt[worst]) worst = 1;
    canvas.print(worst == 0 ? "turn it SCREEN-DOWN and tilt it around" : worst == 2 ? "hold it SCREEN-UP and tilt it around" : "spin it flat, then stand it on edges"); }
}
// The calibration screen (menu > Calibrate compass), shared by the compass and the field-meter apps. It collects by itself and ends by itself:
// a progress bar of the 26 directions, the map of reached cells, a time bar, and one sentence on what to do next. When it ends it shows the result for 3 s.
static uint32_t calResultUntil = 0;
bool calibrationScreen(uint32_t now) {
  mag::V raw; if (magChip != MAG_NONE && magRead(raw) && magCalibrating) magCol.add(raw);
  if (magCalibrating) { bool cell0[27]; int k0 = mag::coverage(magCol.p, magCol.n, [](mag::V v) { return magMap(v); }, cell0); magCalAutoTick(now, k0); if (!magCalibrating) calResultUntil = now + 3500; }
  if (!magCalibrating && now >= calResultUntil) return false;   // nothing to show: the app draws its own screen
  canvas.fillScreen(rgb(8, 18, 28));
  canvas.setTextSize(1); canvas.setTextColor(rgb(226, 217, 139)); canvas.setCursor(8, 6); canvas.print("CALIBRATE COMPASS");
  if (!magCalibrating) {   // the result
    bool ok = strncmp(magCalMsg, "DONE", 4) == 0;
    canvas.setTextSize(2); canvas.setTextColor(ok ? rgb(120, 230, 160) : rgb(255, 120, 100)); canvas.setCursor(8, 60); canvas.print(ok ? "DONE" : "NOT SAVED");
    canvas.setTextSize(1); canvas.setTextColor(rgb(190, 215, 220)); canvas.setCursor(8, 96); canvas.print(magCalMsg);
    canvas.setCursor(8, 120); canvas.print(ok ? "the compass is calibrated" : "the old calibration is kept: try again");
    drawMenu(); screen.drawRGBBitmap(0, 0, canvas.getBuffer(), W, H); return true; }
  bool cell[27]; int k = mag::coverage(magCol.p, magCol.n, [](mag::V v) { return magMap(v); }, cell);
  float frac = fminf(1.0f, k / 14.0f), tfrac = fminf(1.0f, (now - magCalStartedAt) / 90000.0f);
  canvas.setTextColor(rgb(190, 215, 220)); canvas.setCursor(8, 22); canvas.print("Turn the board slowly every way:"); canvas.setCursor(8, 33); canvas.print("flip it, stand it on each edge.");
  canvas.drawRect(8, 48, 224, 12, rgb(90, 120, 125)); canvas.fillRect(10, 50, (int)(220 * frac), 8, frac >= 1 ? rgb(60, 200, 110) : rgb(226, 190, 90));
  canvas.setTextColor(rgb(255, 255, 255)); canvas.setCursor(8, 64); canvas.printf("%d of 26 directions  (%d points)", k, magCol.n);
  drawCoverage(10, 104);
  canvas.setTextColor(rgb(255, 180, 80)); canvas.setCursor(8, 170);
  { int cnt[3] = {0, 0, 0}; for (int i = 0; i < 27; ++i) if (cell[i]) ++cnt[i / 9]; int worst = cnt[0] <= cnt[2] ? 0 : 2; if (cnt[1] < cnt[worst]) worst = 1;
    canvas.print(k >= 14 ? "enough: checking the fit..." : worst == 0 ? "next: SCREEN-DOWN, tilt it around" : worst == 2 ? "next: SCREEN-UP, tilt it around" : "next: spin it flat, then on its edges"); }
  canvas.drawRect(8, 196, 224, 6, rgb(70, 90, 95)); canvas.fillRect(9, 197, (int)(222 * tfrac), 4, rgb(90, 130, 150));
  canvas.setTextColor(rgb(150, 180, 185)); canvas.setCursor(8, 208); canvas.print("ends by itself; BOOT hold: menu > end");
  drawMenu(); screen.drawRGBBitmap(0, 0, canvas.getBuffer(), W, H); return true;
}
void compassFrame(uint32_t now) {
  if (calibrationScreen(now)) return;   // a calibration started from the menu takes over the screen
  static float fa[3], fc[3], shB = 0, shS = 0, shT = 0; static bool seed = false; static uint32_t fresh = 0;
  fl::V3 g, a; bool okA = imuOk && qmiRead6(g, a); mag::V raw; bool okM = magChip != MAG_NONE && magRead(raw);
  if (okM) { fresh = now; if (magStat.on) magStatFeed(raw); if (magCalibrating) magCol.add(raw); }
  if (okA && okM && magCal.valid && !magCalibrating) {
    mag::V c = mag::calibrate(magCal, raw); float al = seed ? 0.25f : 1.0f; seed = true;
    fa[0] += (a.x - fa[0]) * al; fa[1] += (a.y - fa[1]) * al; fa[2] += (a.z - fa[2]) * al; fc[0] += (c.x - fc[0]) * al; fc[1] += (c.y - fc[1]) * al; fc[2] += (c.z - fc[2]) * al;
    float ux = gaxes.swapXY ? fa[1] : fa[0], uy = gaxes.swapXY ? fa[0] : fa[1];   // same axes as the game's boardAttitude
    float pitch = atan2f(-uy, fa[2]) * gaxes.signPitch, roll = atan2f(-ux, fa[2]) * gaxes.signRoll;
    mag::V cv = magMap({fc[0], fc[1], fc[2]}); float b = mag::heading(cv, roll, pitch) * 57.2958f; if (b < 0) b += 360;
    if (!compassHold) { shB = b; shS = mag::len(cv) / magCal.radius; shT = fmaxf(fabsf(roll), fabsf(pitch)) * 57.2958f; }
  }
  const int cx = 120, cy = 128, R = 66;
  canvas.fillScreen(rgb(8, 18, 28));
  canvas.setTextSize(1); canvas.setTextColor(rgb(226, 217, 139)); canvas.setCursor(8, 6); canvas.print("COMPASS TEST");
  bool ready = magChip != MAG_NONE && magCal.valid && !magCalibrating && seed;
  if (ready) {
    static const char *card[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    canvas.setTextSize(4); canvas.setTextColor(compassHold ? rgb(255, 209, 102) : rgb(255, 255, 255)); canvas.setCursor(8, 20); canvas.printf("%3d", (int)(shB + 0.5f) % 360);
    canvas.setTextSize(2); canvas.setCursor(118, 24); canvas.print("deg"); canvas.setCursor(118, 42); canvas.print(card[(int)((shB + 22.5f) / 45) % 8]);
    canvas.drawCircle(cx, cy, R, rgb(120, 150, 155));
    float th = -shB * 0.0174533f, nx = sinf(th), ny = -cosf(th);   // north's direction on the screen: the board's nose is the top
    canvas.drawLine(cx, cy, cx + (int)(nx * R), cy + (int)(ny * R), rgb(255, 90, 90)); canvas.drawLine(cx, cy, cx - (int)(nx * R * 0.6f), cy - (int)(ny * R * 0.6f), rgb(150, 180, 185));
    canvas.setTextSize(1); canvas.setTextColor(rgb(255, 90, 90)); canvas.setCursor(cx + (int)(nx * (R + 10)) - 3, cy + (int)(ny * (R + 10)) - 4); canvas.print("N");
    canvas.fillTriangle(cx, cy - R - 6, cx - 5, cy - R - 14, cx + 5, cy - R - 14, rgb(110, 200, 140));   // the board's nose
    bool badS = fabsf(shS - 1) > 0.25f, badT = shT > 35;
    canvas.setTextColor(badS ? rgb(255, 180, 80) : rgb(120, 230, 160)); canvas.setCursor(8, 192); canvas.printf("map %d (BOOT tap: next)", (int)magMapIdx); canvas.setCursor(8, 204); canvas.printf("field %.2f%s", shS, badS ? " BAD" : " ok");
    canvas.setTextColor(badT ? rgb(255, 180, 80) : rgb(120, 230, 160)); canvas.setCursor(120, 204); canvas.printf("tilt %.0f%s", shT, badT ? " FLATTEN" : "");
  } else {
    canvas.setTextSize(1); canvas.setTextColor(rgb(255, 180, 80)); canvas.setCursor(8, 60);
    if (magChip == MAG_NONE) canvas.print("no compass chip: run I2CSCAN");
    else if (magCalibrating) { canvas.setTextColor(rgb(255, 209, 102)); canvas.print("MAGCAL running: turn the board every way"); drawCoverage(10, 100); canvas.setTextColor(rgb(190, 215, 220)); canvas.setCursor(8, 76); canvas.print("green = reached, red = not yet. Send MAGDONE when 24+"); }
    else if (!magCal.valid) { canvas.print("not calibrated: send MAGCAL, turn"); canvas.setCursor(8, 76); canvas.print("the board every way, then MAGDONE"); }
    else { canvas.print("waiting for readings..."); canvas.setCursor(8, 76); canvas.printf("imuOk=%d accel read=%d  mag read=%d", (int)imuOk, (int)okA, (int)okM); }
  }
  canvas.setTextSize(1); canvas.setTextColor(rgb(150, 180, 185)); canvas.setCursor(8, 218); canvas.print(compassHold ? "HELD  PLUS: release" : "PLUS: hold reading"); canvas.setCursor(8, 228); canvas.print("hold BOOT: menu");
  if (now - fresh > 500 && magChip != MAG_NONE) { canvas.setTextColor(rgb(255, 90, 90)); canvas.setCursor(150, 6); canvas.print("NO DATA"); }
  drawMenu();
  screen.drawRGBBitmap(0, 0, canvas.getBuffer(), W, H);
}

// Field meter app (see fieldStart in GameLink.h). Reads the compass chip about 50 times a second; nothing here changes any setting.
void fieldFrame(uint32_t now) {
  if (calibrationScreen(now)) return;
  static float lastRaw = 0; static float hist[200]; static int hn = 0, hi = 0; static float maxMag = 0, minMag = 1e9f, lastMag = 0; static mag::V last = {0, 0, 0}; static uint32_t lastRead = 0, resetAt = 0; static int spikes = 0;
  mag::V raw; bool got = magChip != MAG_NONE && magRead(raw);
  float rawMag = 0;
  if (got) { lastRead = now; last = raw; rawMag = mag::len(raw); lastMag = magCal.valid ? mag::len(mag::calibrate(magCal, raw)) : rawMag; lastRaw = rawMag; if (!fieldHold) { hist[hi] = lastMag; hi = (hi + 1) % 200; if (hn < 200) ++hn; if (lastMag > maxMag) maxMag = lastMag; if (lastMag < minMag) minMag = lastMag; if (lastMag > 100) ++spikes; } }
  bool cal = magCal.valid; float radius = cal ? magCal.radius : 43.0f;   // 43 uT is about the earth's field here
  canvas.fillScreen(rgb(8, 18, 28));
  canvas.setTextSize(1); canvas.setTextColor(rgb(226, 217, 139)); canvas.setCursor(8, 6); canvas.print(magCal.valid ? "FIELD METER  (uT, calibrated)" : "FIELD METER  (uT, RAW: not calibrated)");
  bool strong = lastMag > radius * 1.5f; bool weak = lastMag < radius * 0.5f;
  canvas.setTextSize(4); canvas.setTextColor(strong ? rgb(255, 90, 90) : weak ? rgb(255, 180, 80) : rgb(120, 230, 160)); canvas.setCursor(8, 20); canvas.printf("%4.0f", lastMag);
  canvas.setTextSize(2); canvas.setTextColor(rgb(190, 215, 220)); canvas.setCursor(120, 24); canvas.print("uT"); canvas.setCursor(120, 44); canvas.printf("x%.1f", lastMag / radius);
  canvas.setTextSize(1); canvas.setCursor(8, 64); canvas.setTextColor(rgb(150, 180, 185)); canvas.printf("raw %5.0f  xyz %5.0f %5.0f %5.0f", lastRaw, last.x, last.y, last.z);
  // graph: the last 200 readings; green band = 0.8..1.2 x the calibrated field (what the compass accepts)
  const int gx = 8, gy = 80, gw = 224, gh = 90; float top = fmaxf(radius * 3.0f, maxMag * 0.5f > radius * 3.0f ? maxMag : radius * 3.0f);
  canvas.drawRect(gx - 1, gy - 1, gw + 2, gh + 2, rgb(60, 80, 90));
  { int y0 = gy + gh - (int)(gh * radius * 1.2f / top), y1 = gy + gh - (int)(gh * radius * 0.8f / top); if (y0 < gy) y0 = gy; canvas.fillRect(gx, y0, gw, y1 - y0 + 1, rgb(18, 50, 36)); }
  for (int k = 0; k < hn; ++k) { int idx = (hi - hn + k + 200) % 200; int px = gx + k * gw / 200; int ph = (int)(gh * fminf(hist[idx], top) / top); canvas.drawFastVLine(px, gy + gh - ph, ph, hist[idx] > radius * 1.2f || hist[idx] < radius * 0.8f ? rgb(255, 120, 90) : rgb(110, 200, 140)); }
  canvas.setTextColor(rgb(190, 215, 220)); canvas.setCursor(8, 176); canvas.printf("max %.0f  min %.0f  >100uT: %d", maxMag, hn ? minMag : 0.0f, spikes);
  canvas.setCursor(8, 188); if (!cal) canvas.print("(not calibrated: 43 uT used as reference)"); else canvas.printf("calibrated field %.1f uT, accepted %.0f..%.0f", radius, radius * 0.8f, radius * 1.2f);
  if (magCalibrating) { canvas.fillRect(0, 76, 240, 110, rgb(8, 18, 28)); canvas.setTextColor(rgb(255, 209, 102)); canvas.setCursor(8, 78); canvas.print("MAGCAL running: turn the board every way"); drawCoverage(10, 104); }
  canvas.setCursor(8, 204); canvas.setTextColor(rgb(150, 180, 185)); canvas.print(fieldHold ? "HELD  PLUS: release" : "PLUS: hold / release"); canvas.setCursor(8, 216); canvas.print("BOOT tap: clear max/min   hold BOOT: menu");
  if (now - lastRead > 500) { canvas.setTextColor(rgb(255, 90, 90)); canvas.setCursor(150, 6); canvas.print("NO DATA"); }
  if (evBootTapField) { evBootTapField = false; maxMag = 0; minMag = 1e9f; spikes = 0; hn = 0; hi = 0; (void)resetAt; }
  drawMenu();
  screen.drawRGBBitmap(0, 0, canvas.getBuffer(), W, H);
}

void gameLoopFrame(uint32_t now) {
  static uint32_t lastPush = 0;
  if (!gameWsReady && networkReady) gameServerStart();   // the hotspot came up after the game started (WiFi was off): bring the web server up now
  if (axesDirty) { axesDirty = false; saveAxes(); }
  canvas.fillScreen(rgb(8, 18, 28));
  canvas.setTextSize(2); canvas.setTextColor(rgb(226, 217, 139)); canvas.setCursor(20, 14); canvas.print("DRONE SIM");
  canvas.setTextSize(1); canvas.setTextColor(rgb(190, 215, 220));
  canvas.setCursor(20, 44); canvas.printf("IMU %s  %.0f Hz  %s", imuOk ? "ok" : "FAIL", gs.rate, gs.calibrated ? "ready" : "hold still...");
  canvas.setCursor(20, 60); canvas.printf("roll %5.1f  pitch %5.1f  yaw %5.1f", gs.board.roll * 57.3f, gs.board.pitch * 57.3f, gs.board.yaw * 57.3f);
  canvas.setCursor(20, 68); canvas.setTextColor(fabsf(gs.cmd.yawRate) > 0.01f ? rgb(255, 180, 80) : rgb(120, 230, 160)); canvas.printf("ycmd %+5.1f deg/s  gate %.1f", gs.cmd.yawRate * 57.3f, gameYawTrust);   // short enough for the 240 px screen canvas.setTextColor(rgb(190, 215, 220));
  canvas.setCursor(20, 76); canvas.printf("alt %.1f m  speed %.1f m/s", gs.drone.pos.z, fl::len(gs.drone.vel));
  { float brg = (float)magHeadingNow * 57.2958f; if (brg < 0) brg += 360; if (brg >= 360) brg -= 360;   // compass bearing of the nose, clockwise from magnetic north, like a phone compass (valid when the board is held flat)
    canvas.setTextColor(magChip == MAG_NONE ? rgb(255, 90, 90) : !magCal.valid ? rgb(255, 180, 80) : fabsf(magStrengthNow - 1) > 0.25f ? rgb(255, 180, 80) : rgb(120, 230, 160)); canvas.setCursor(20, 88);
    if (magChip == MAG_NONE) canvas.print("COMPASS none"); else if (!magCal.valid) canvas.print("COMPASS not calibrated"); else canvas.printf("COMPASS %3.0f deg  str %.2f", brg, magStrengthNow);
    canvas.setTextColor(rgb(190, 215, 220)); }
  { canvas.setTextColor(!magCal.valid || !magEnabled ? rgb(110, 130, 135) : rgb(120, 230, 160)); canvas.setCursor(20, 154);   // is the compass correcting the yaw? err = how far the gyro yaw would be off
    if (!magCal.valid || !magEnabled) canvas.print("yaw lock: off"); else canvas.printf("yaw lock: on  err %+.0f", ahrs9.err * 57.3f); canvas.setTextColor(rgb(190, 215, 220)); }
  // throttle bar
  canvas.drawRect(20, 98, 200, 16, rgb(120, 150, 155));
  canvas.fillRect(22, 100, (int)(196 * gs.throttle), 12, gs.throttle > dparams.hoverThrottle() ? rgb(255, 180, 80) : rgb(110, 200, 140));
  canvas.drawFastVLine(22 + (int)(196 * dparams.hoverThrottle()), 94, 24, rgb(255, 209, 102));  // hover point: lift-off needs throttle above it
  canvas.setCursor(20, 120); canvas.printf("throttle %d%%  (lift-off > %d%%)", (int)(gs.throttle * 100 + 0.5f), (int)(dparams.hoverThrottle() * 100 + 1.5f));
  canvas.setTextColor(gs.plus ? rgb(255, 209, 102) : rgb(110, 130, 135)); canvas.setCursor(20, 130);
  canvas.printf("PLUS %s %s", gs.plus ? "DOWN" : "up", gs.gmode == 1 ? "(raising)" : gs.gmode == 2 ? "(lowering)" : "");
  canvas.setTextColor(rgb(190, 215, 220));
  canvas.setTextColor(rgb(255, 255, 255)); canvas.setCursor(20, 146);
  canvas.printf("http://%s:8080", networkReady ? WiFi.softAPIP().toString().c_str() : "(WiFi off)");
  canvas.setTextColor(rgb(150, 180, 185));
  canvas.setCursor(20, 170); canvas.print("PLUS hold: throttle up");
  canvas.setCursor(20, 182); canvas.print("PLUS tap+hold: throttle down");
  canvas.setCursor(20, 194); canvas.print("Hold BOOT: menu");
  if (gs.drone.crashed) { canvas.setTextSize(2); canvas.setTextColor(rgb(255, 90, 90)); canvas.setCursor(60, 212); canvas.print("CRASHED"); }
  drawMenu();
  screen.drawRGBBitmap(0, 0, canvas.getBuffer(), W, H);
  if (now - lastPush >= 25 && gameWsReady) {
    lastPush = now;
    const fl::Drone &d = gs.drone;
    char msg[1500];
    const long utc = clockSynced() ? (long)time(nullptr) : 0;   // the board's own NTP time (UTC, seconds); 0 = not synced. The page uses it when the phone's clock looks wrong.
    int n = snprintf(msg, 400,
      "{\"ut\":%ld,\"ts\":%lu,\"cy\":%d,\"hv\":%.3f,\"sb\":%d,\"sv\":%d,\"tn\":%.2f,\"p\":[%.2f,%.2f,%.2f],\"a\":[%.3f,%.3f,%.3f],\"v\":[%.2f,%.2f,%.2f],\"t\":%.2f,\"e\":%.2f,\"c\":%d,\"r\":%.0f,\"cal\":%d,\"b\":[%.1f,%.1f,%.1f]}",
      utc, (unsigned long)now, cityNow, dparams.hoverThrottle(), soundToBoard ? 1 : 0, (int)soundVolume, audioMix.turn, d.pos.x, d.pos.y, d.pos.z, d.roll, d.pitch, d.yaw, d.vel.x, d.vel.y, d.vel.z, gs.throttle, d.thrustEff, d.crashed, gs.rate, gs.calibrated,
      gs.board.roll * 57.3f, gs.board.pitch * 57.3f, gs.board.yaw * 57.3f);
    if (n > 0 && n < 395 && msg[n - 1] == '}') {   // append the practice state as one more field "x": {...}; the flight packet stays first and complete
      char px[1000]; pr::pack(pgame, px, sizeof px);
      int m = snprintf(msg + n - 1, sizeof msg - (n - 1), ",\"x\":%s}", px); if (m > 0 && n - 1 + m < (int)sizeof msg) n = n - 1 + m; else n = (int)strlen(msg);
    }
    wsBroadcast(msg, n);
  }
}

void loop() {
  uint32_t now = millis();
  phoneTick(now);
  magIdleTick(now);   // lets MAGSTAT / MAGCAL read the compass outside the game (the flight loop only runs inside it)
  now = millis();
  if (appMode == MODE_GAME) {
    if (now - lastFrame < 33) { delay(1); return; }
    lastFrame = now; gameLoopFrame(now); return;
  }
  if (appMode == MODE_COMPASS) {
    if (now - lastFrame < 33) { delay(1); return; }
    lastFrame = now; compassFrame(now); return;
  }
  if (appMode == MODE_FIELD) {
    if (now - lastFrame < 20) { delay(1); return; }
    lastFrame = now; fieldFrame(now); return;
  }
  if (now - lastFrame < 16) return;
  float dt = fminf((now - lastFrame) / 1000.0f, 0.25f);
  lastFrame = now;
  float t = now / 1000.0f;
  canvas.fillScreen(ST77XX_BLACK);
  drawPlants(t);
  updateBottom(dt, t);
  updateSwimmers(dt, now);
  feedTick(dt, t);
  feedEatMain();
  critterUpdate(dt, now, t);
  critterDraw(t);
  drawFood();
  if (fishVisible(2)) drawOctopus(t);
  if (fishVisible(3)) drawCrab(t);
  creatureBubbles(now, t);
  for (auto &b : bubbles) {
    b.y -= b.speed * dt;
    if (b.y < -4) { b.y = 225; b.x = random(10, 231); }
    int x = (int)(b.x + sinf(t * 1.4f + b.phase) * 3);
    canvas.drawCircle(x, (int)b.y, b.radius, b.radius > 1 ? 0x5AEB : 0x3186);
  }
  for (auto &b : mouthBubbles) {
    if (!b.active) continue;
    b.age += dt;
    b.y -= b.speed * dt;
    b.x += b.vx * expf(-b.age * 0.8f) * dt;
    if (b.y < -5 || b.age > 9) { b.active = false; continue; }
    int radius = b.age < 0.7f ? 1 : (b.age < 2.2f ? 2 : 3);
    int x = (int)(b.x + sinf(b.age * 2.2f + b.phase) * fminf(b.age, 2.0f));
    canvas.drawCircle(x, (int)b.y, radius, b.age < 3.5f ? 0xBDF7 : 0x6B6D);
  }
  for (auto &f : fish) {
    if (!fishVisible(&f - fish)) continue;
    constexpr int chars = 7;
    int width = chars * 6 * f.scale;
    Wander &motion = swimmers[&f - fish];
    f.x = motion.x; f.y = motion.y;
    f.direction = motion.direction;
    float baseY = f.y + sinf(t * 0.7f + f.phase) * 5
                      + sinf(t * 1.4f + f.phase * 1.3f) * 1.5f;
    drawTurningBody("><(((o>", "<o)))><", chars, f.x + width / 2.0f, baseY, f.scale, faceMain[&f - fish], f.direction,
                    t * 4.0f + f.phase, 0.8f, 0.4f, 0.32f, 0, f.color, 2, growFactor(mainAteAt[&f - fish], now));
    int finX = (int)f.x + width / 2;
    int finY = (int)(baseY + sinf(t * 4.0f - 3 * 0.8f + f.phase) * 1.36f) + 7 * f.scale;
    canvas.drawLine(finX, finY, finX + (sinf(t * 5 + f.phase) > 0 ? 2 : -2), finY + 2, FIN_INK);
    float mouthX = f.direction > 0 ? f.x + width - 2 * f.scale : f.x;
    float mouthY = baseY + sinf(t * 4.0f + f.phase) * 0.4f + 3 * f.scale;
    if ((int32_t)(now - f.nextSpit) >= 0) {
      if (mouthX > 5 && mouthX < W - 5) {
        if (!f.burstRemaining) f.burstRemaining = random(2, 4);
        for (auto &b : mouthBubbles) {
          if (b.active) continue;
          b = {mouthX + f.direction * 3, mouthY, f.direction * 7.0f,
               (float)random(18, 26), 0, f.phase, true};
          emittedBubbles++;
          break;
        }
        --f.burstRemaining;
        f.nextSpit = now + (f.burstRemaining ? 420 : random(3500, 6000));
      } else {
        f.nextSpit = now + 400;
      }
    }
  }
  drawClock(now);
  drawMenu();
  screen.drawRGBBitmap(0, 0, canvas.getBuffer(), W, H);
  frames++;
  if (now - lastLog > 5000) {
    static uint32_t lastFrames = 0;
    uint32_t lastLogAt = lastLog;
    lastLog = now;
    if (!statusLog) { lastFrames = frames; return; }
    Serial.printf("REEF_LINK_STABLE_V30 alive fps=%lu frames=%lu uptime=%lu freeheap=%lu emitted=%lu avoided=%lu wraps=%lu\n",
                  (unsigned long)((frames-lastFrames)*1000/(now-lastLogAt?now-lastLogAt:1)), (unsigned long)frames, (unsigned long)now, (unsigned long)ESP.getFreeHeap(),
                  (unsigned long)emittedBubbles, (unsigned long)avoidedMoves, (unsigned long)edgePasses);
    lastFrames = frames;
  }
}
