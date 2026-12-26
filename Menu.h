#pragma once
// Settings menu: hold BOOT 2 s to open. BOOT tap = next item, PLUS = change/select.
// Outside the menu, PLUS shows the city clock for 3 s.
// GPIO0 is only special at reset, so it is a normal button once the sketch runs.
#define PLUS_PIN 4
bool menuOpen = false; volatile bool evBootTapField = false;
int menuSel = 0;
uint32_t menuIdleAt = 0;
constexpr int MENU_ITEMS = 10;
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
  switch (menuSel) {
    case 0: if (wifiIsOn()) wifiOff(); else { preferences.putBool("wifiEnabled", true); networkWanted = true; } break;
    case 1: { int i = 0; while (i < 4 && BRIGHT_LEVELS[i] <= brightness) ++i; brightness = BRIGHT_LEVELS[i % 4];
              preferences.putUChar("bright", brightness); applyBrightness(); } break;
    case 2: transferMode = (transferMode + 1) % 3; preferences.putUChar("tmode", transferMode); break;
    case 3: heartsOn = !heartsOn; preferences.putBool("hearts", heartsOn); break;
    case 4: micEnabled = !micEnabled; preferences.putBool("micOn", micEnabled); break;
    case 5: soundVolume = soundVolume >= 100 ? 0 : (uint8_t)(soundVolume + 20 > 100 ? 100 : soundVolume + 20); saveSound(); break;
    case 6: menuOpen = false; if (appMode == MODE_GAME) gameStop(); else if (appMode == MODE_COMPASS) compassStop(); else if (appMode == MODE_FIELD) fieldStop(); else gameStart(); return;
    case 7: menuOpen = false; if (appMode == MODE_COMPASS) compassStop(); else { if (appMode == MODE_GAME) gameStop(); if (appMode == MODE_FIELD) fieldStop(); compassStart(); } return;
    case 8: menuOpen = false; if (appMode == MODE_FIELD) fieldStop(); else { if (appMode == MODE_GAME) gameStop(); if (appMode == MODE_COMPASS) compassStop(); fieldStart(); } return;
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
  else if (tap && menuOpen) { menuSel = (menuSel + 1) % MENU_ITEMS; menuIdleAt = now; }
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
  canvas.fillRoundRect(14, 10, 212, 220, 8, rgb(10, 20, 30));
  canvas.drawRoundRect(14, 10, 212, 220, 8, rgb(120, 190, 200));
  canvas.setTextSize(2);
  canvas.setTextColor(rgb(226, 217, 139)); canvas.setCursor(78, 16); canvas.print("SETTINGS");
  char l[MENU_ITEMS][24];
  snprintf(l[0], 24, "WiFi: %s", networkReady ? "ON" : networkWanted ? "..." : "OFF");
  snprintf(l[1], 24, "Light: %d%%", brightness);
  snprintf(l[2], 24, "Mode: %s", transferMode == 0 ? "Free" : transferMode == 1 ? "No cross" : "Manual");
  snprintf(l[3], 24, "Hearts: %s", heartsOn ? "ON" : "OFF");
  snprintf(l[4], 24, "Mic: %s", micEnabled ? "ON" : "OFF");
  snprintf(l[5], 24, "Volume: %d%%", soundVolume);
  snprintf(l[6], 24, appMode == MODE_AQUARIUM ? "Play: Drone" : "Back: Aquarium");
  snprintf(l[7], 24, appMode == MODE_COMPASS ? "Compass: stop" : "Compass test");
  snprintf(l[8], 24, appMode == MODE_FIELD ? "Field meter: stop" : "Field meter");
  snprintf(l[9], 24, "Exit");
  for (int i = 0; i < MENU_ITEMS; ++i) {
    int y = 34 + i * 18;
    if (i == menuSel) canvas.fillRect(22, y - 3, 196, 17, rgb(60, 120, 130));
    canvas.setTextColor(i == menuSel ? ST77XX_WHITE : rgb(150, 190, 195));
    canvas.setCursor(32, y + 2); canvas.print(l[i]);
  }
  canvas.setTextSize(1); canvas.setTextColor(rgb(120, 150, 155));
  canvas.setCursor(34, 216); canvas.print("BOOT: next   PLUS: change");
}
