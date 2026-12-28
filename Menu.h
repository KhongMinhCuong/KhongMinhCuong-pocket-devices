#pragma once
// Settings menu: hold BOOT 2 s to open. BOOT tap = next item, PLUS = change/select.
// Outside the menu, PLUS shows the city clock for 3 s.
// GPIO0 is only special at reset, so it is a normal button once the sketch runs.
#define PLUS_PIN 4
bool menuOpen = false; volatile bool evBootTapField = false;
int menuSel = 0;
uint32_t menuIdleAt = 0;
enum MenuId : uint8_t { MI_WIFI, MI_LIGHT, MI_MODE, MI_HEART, MI_MIC, MI_VOL, MI_DRONE, MI_COMPASS, MI_FIELD, MI_UPDATE, MI_MAPS, MI_CAL, MI_EXIT };
// Items that only mean something in one app (hearts, mic, fish transfer mode) are listed only while that app is on screen.
int menuItems(uint8_t *ids) {
  int n = 0; const bool tank = appMode == MODE_AQUARIUM;
  ids[n++] = MI_WIFI; ids[n++] = MI_LIGHT;
  if (tank) { ids[n++] = MI_MODE; ids[n++] = MI_HEART; ids[n++] = MI_MIC; }
  ids[n++] = MI_VOL; if (appMode == MODE_COMPASS || appMode == MODE_FIELD) ids[n++] = MI_CAL;   // calibrate the compass module: only inside the compass or the field-meter app
  ids[n++] = MI_DRONE; ids[n++] = MI_COMPASS; ids[n++] = MI_FIELD; ids[n++] = MI_UPDATE; ids[n++] = MI_MAPS; ids[n++] = MI_EXIT;
  return n;
}
const uint8_t BRIGHT_LEVELS[4] = {25, 50, 75, 100};

void applyBrightness() { ledcWrite(LCD_BL, (uint32_t)brightness * 255 / 100); }
void loadSettings() {
  brightness = preferences.getUChar("bright", 100);
  if (brightness < 5 || brightness > 100) brightness = 100;
  heartsOn = preferences.getBool("hearts", true);
  micEnabled = preferences.getBool("micOn", true);
  applyBrightness();
}
void wifiOff() {
  preferences.putBool("wifiEnabled", false);
  preferences.putBool("radioTrial", false);
  radioTrial = false; networkWanted = false;
  if (networkReady) { server.stop(); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); networkReady = false; }
  Serial.println("PHONE_WIFI_OFF");
}
bool wifiIsOn() { return networkReady || networkWanted; }

void menuSelect() {
  uint8_t ids[MI_EXIT + 1]; int n = menuItems(ids); if (menuSel >= n) menuSel = 0;
  switch (ids[menuSel]) {
    case MI_WIFI: if (wifiIsOn()) wifiOff(); else { preferences.putBool("wifiEnabled", true); networkWanted = true; } break;
    case MI_LIGHT: { int i = 0; while (i < 4 && BRIGHT_LEVELS[i] <= brightness) ++i; brightness = BRIGHT_LEVELS[i % 4];
              preferences.putUChar("bright", brightness); applyBrightness(); } break;
    case MI_MODE: transferMode = (transferMode + 1) % 3; preferences.putUChar("tmode", transferMode); break;
    case MI_HEART: heartsOn = !heartsOn; preferences.putBool("hearts", heartsOn); break;
    case MI_MIC: micEnabled = !micEnabled; preferences.putBool("micOn", micEnabled); break;
    case MI_VOL: soundVolume = soundVolume >= 100 ? 0 : (uint8_t)(soundVolume + 20 > 100 ? 100 : soundVolume + 20); saveSound(); break;
    case MI_DRONE: menuOpen = false; if (appMode == MODE_GAME) gameStop(); else if (appMode == MODE_COMPASS) compassStop(); else if (appMode == MODE_FIELD) fieldStop(); else gameStart(); return;
    case MI_COMPASS: menuOpen = false; if (appMode == MODE_COMPASS) compassStop(); else { if (appMode == MODE_GAME) gameStop(); if (appMode == MODE_FIELD) fieldStop(); compassStart(); } return;
    case MI_FIELD: menuOpen = false; if (appMode == MODE_FIELD) fieldStop(); else { if (appMode == MODE_GAME) gameStop(); if (appMode == MODE_COMPASS) compassStop(); fieldStart(); } return;
    case MI_CAL: menuOpen = false; if (magCalibrating) magCalFinish(); else magCalBegin(true); return;   // starts the guided calibration on the screen (no computer); selecting it again while it runs ends it now
    case MI_UPDATE: menuOpen = false; otaUpdate(); return;
    case MI_MAPS: menuOpen = false; mapsUpdate(); return;
    default: menuOpen = false;
  }
}

// ---- Buttons: sampled by their own 200 Hz task, so slow frames or Wi-Fi handling never lose a press ----
// BOOT: hold 0.8 s = open the menu. In the menu: tap = next item. PLUS: select (menu) / recentre or throttle (game) / clock (tank).
struct Btn { bool raw = false, stable = false; uint32_t changedAt = 0, downAt = 0; };
volatile bool bootDownNow = false, plusDownNow = false;     // debounced levels
volatile uint32_t bootDownAt = 0;
volatile bool evBootLong = false, evBootTap = false, evPlusDown = false, evPlusUp = false;
extern volatile bool fireReq;
constexpr uint32_t DEBOUNCE_MS = 25, LONG_MS = 800;

void buttonTask(void *) {
  Btn b, p; bool longSent = false;
  for (;;) {
    uint32_t now = millis();
    bool rb = digitalRead(0) == LOW, rp = digitalRead(PLUS_PIN) == LOW;
    if (rb != b.raw) { b.raw = rb; b.changedAt = now; }
    if (rp != p.raw) { p.raw = rp; p.changedAt = now; }
    if (b.raw != b.stable && now - b.changedAt >= DEBOUNCE_MS) {
      b.stable = b.raw; bootDownNow = b.stable;
      if (b.stable) { b.downAt = now; bootDownAt = now; longSent = false; }
      else if (!longSent) evBootTap = true;                  // released before the long threshold
    }
    if (b.stable && !longSent && now - b.downAt >= LONG_MS) { longSent = true; evBootLong = true; }
    if (p.raw != p.stable && now - p.changedAt >= DEBOUNCE_MS) {
      p.stable = p.raw; plusDownNow = p.stable;
      if (p.stable) evPlusDown = true; else evPlusUp = true;
    }
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}
void buttonsInit() {
  pinMode(0, INPUT_PULLUP); pinMode(PLUS_PIN, INPUT_PULLUP);
  xTaskCreatePinnedToCore(buttonTask, "btn", 2048, nullptr, 4, nullptr, 1);
}

void menuTick(uint32_t now) {
  bool tap = evBootTap, lng = evBootLong, pd = evPlusDown, pu = evPlusUp;
  evBootTap = evBootLong = evPlusDown = evPlusUp = false;
  if (lng) { menuOpen = !menuOpen; menuSel = 0; menuIdleAt = now; }          // hold BOOT toggles the menu
  else if (tap && menuOpen) { { uint8_t ids[MI_EXIT + 1]; menuSel = (menuSel + 1) % menuItems(ids); } menuIdleAt = now; }
  else if (tap && appMode == MODE_FIELD) evBootTapField = true;   // clear the max / min readings
  else if (tap && appMode == MODE_COMPASS) { magMapIdx = (magMapIdx + 1) & 15; magSave(); }   // cycle the module mounting until the needle matches a phone compass
  else if (tap && appMode == MODE_GAME) fireReq = true;                      // in the game a BOOT tap fires a tag round (the menu is closed)
  if (menuOpen) { if (pd) { menuIdleAt = now; menuSelect(); } }
  else if (appMode == MODE_GAME) { /* PLUS is read as a level by the game task */ }
  else if (appMode == MODE_COMPASS) { if (pd) compassHold = !compassHold; }
  else if (appMode == MODE_FIELD) { if (pd) fieldHold = !fieldHold; }
  else if (pd) clockShowUntil = now + 3000;
  if (menuOpen && now - menuIdleAt > 15000) menuOpen = false;
}

void drawMenu() {
  if (!menuOpen) return;
  constexpr int ROWS = 6, ROW_H = 27, LIST_Y = 40;   // 6 visible rows, 27 px apart (text is 16 px tall): the list scrolls to follow the selection
  static int top = 0;
  uint8_t ids[MI_EXIT + 1]; const int n = menuItems(ids); if (menuSel >= n) menuSel = 0;
  top = menuSel - 3;                                   // the selection sits on the 4th row, so the next two items stay visible below it
  if (top > n - ROWS) top = n - ROWS;                  // near the end the list stops scrolling and the selection moves down to the last row
  if (top < 0) top = 0;
  canvas.fillRoundRect(14, 10, 212, 220, 8, rgb(10, 20, 30));
  canvas.drawRoundRect(14, 10, 212, 220, 8, rgb(120, 190, 200));
  canvas.setTextSize(2);
  canvas.setTextColor(rgb(226, 217, 139)); canvas.setCursor(40, 16); canvas.print("SETTINGS");
  canvas.setTextSize(1); canvas.setTextColor(rgb(120, 150, 155)); canvas.setCursor(176, 20); canvas.printf("%d/%d", menuSel + 1, n);
  canvas.setTextSize(2);
  for (int r = 0; r < ROWS && top + r < n; ++r) {
    const int i = top + r; char l[24];
    switch (ids[i]) {
      case MI_WIFI: snprintf(l, 24, "WiFi: %s", networkReady ? "ON" : networkWanted ? "..." : "OFF"); break;
      case MI_LIGHT: snprintf(l, 24, "Light: %d%%", brightness); break;
      case MI_MODE: snprintf(l, 24, "Mode: %s", transferMode == 0 ? "Free" : transferMode == 1 ? "No cross" : "Manual"); break;
      case MI_HEART: snprintf(l, 24, "Hearts: %s", heartsOn ? "ON" : "OFF"); break;
      case MI_MIC: snprintf(l, 24, "Mic: %s", micEnabled ? "ON" : "OFF"); break;
      case MI_VOL: snprintf(l, 24, "Volume: %d%%", soundVolume); break;
      case MI_DRONE: snprintf(l, 24, appMode == MODE_AQUARIUM ? "Play: Drone" : "Back: Aquarium"); break;
      case MI_COMPASS: snprintf(l, 24, appMode == MODE_COMPASS ? "Compass: stop" : "Compass test"); break;
      case MI_FIELD: snprintf(l, 24, appMode == MODE_FIELD ? "Field: stop" : "Field meter"); break;
      case MI_UPDATE: snprintf(l, 24, "Update FW"); break;
      case MI_MAPS: snprintf(l, 24, "Update maps"); break;
      case MI_CAL: snprintf(l, 24, magCalibrating ? "Calibrate: end" : "Calibrate compass"); break;
      default: snprintf(l, 24, "Exit");
    }
    const int y = LIST_Y + r * ROW_H;
    if (i == menuSel) canvas.fillRoundRect(20, y - 4, 190, 24, 5, rgb(60, 120, 130));
    canvas.setTextColor(i == menuSel ? ST77XX_WHITE : rgb(150, 190, 195));
    canvas.setCursor(28, y); canvas.print(l);
  }
  { const uint16_t ac = rgb(226, 217, 139);   // more above / below the window
    if (top > 0) canvas.fillTriangle(216, 40, 212, 46, 220, 46, ac);
    if (top + ROWS < n) canvas.fillTriangle(216, 200, 212, 194, 220, 194, ac); }
  canvas.setTextSize(1); canvas.setTextColor(rgb(120, 150, 155));
  canvas.setCursor(34, 216); canvas.print("BOOT: next   PLUS: change");
}
