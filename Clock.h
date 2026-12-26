#pragma once
// City clock: home Wi-Fi (STA, alongside the phone hotspot) + NTP. PLUS shows the time for 3 s.
#include <time.h>
struct City { const char *name, *tz; };
const City CITIES[] = {  // order must match CITY_NAMES in WebPage.h
  {"Ha Noi", "<+07>-7"}, {"Bangkok", "<+07>-7"}, {"Singapore", "<+08>-8"}, {"Beijing", "CST-8"},
  {"Tokyo", "JST-9"}, {"Seoul", "KST-9"}, {"Delhi", "IST-5:30"}, {"Dubai", "<+04>-4"},
  {"Moscow", "MSK-3"}, {"London", "GMT0BST,M3.5.0/1,M10.5.0"}, {"Paris", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Berlin", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"New York", "EST5EDT,M3.2.0,M11.1.0"},
  {"Chicago", "CST6CDT,M3.2.0,M11.1.0"}, {"Los Angeles", "PST8PDT,M3.2.0,M11.1.0"},
  {"Sydney", "AEST-10AEDT,M10.1.0,M4.1.0/3"}, {"Sao Paulo", "<-03>3"}};
constexpr int CITY_COUNT = sizeof(CITIES) / sizeof(CITIES[0]);
uint8_t cityIdx = 0;
char staSsid[33] = {}, staPass[64] = {};
bool sntpStarted = false;
uint32_t clockShowUntil = 0;

bool clockSynced() { return time(nullptr) > 1700000000; }
void clockApplyTz() { setenv("TZ", CITIES[cityIdx].tz, 1); tzset(); }
bool clockWantsSta() { return staSsid[0]; }
void clockStaBegin() {
  if (!staSsid[0]) return;
  WiFi.setAutoReconnect(true);
  WiFi.begin(staSsid, staPass);
  if (!sntpStarted) { configTzTime(CITIES[cityIdx].tz, "pool.ntp.org", "time.google.com"); sntpStarted = true; }
  clockApplyTz();
}
void clockInit() {
  String s = preferences.getString("ssid", ""), p = preferences.getString("wpass", "");
  strncpy(staSsid, s.c_str(), 32); strncpy(staPass, p.c_str(), 63);
  cityIdx = preferences.getUChar("city", 0); if (cityIdx >= CITY_COUNT) cityIdx = 0;
  clockApplyTz();
}
bool clockSetWifi(const String &s, const String &p) {
  if (s.length() > 32 || p.length() > 63 || (p.length() && p.length() < 8)) return false;
  strncpy(staSsid, s.c_str(), 32); staSsid[32] = 0; strncpy(staPass, p.c_str(), 63); staPass[63] = 0;
  preferences.putString("ssid", s); preferences.putString("wpass", p);
  if (!networkReady) return true;
  if (!s.length()) { WiFi.disconnect(false); return true; }
  WiFi.mode(WIFI_AP_STA);
  clockStaBegin();
  WiFi.disconnect(false); WiFi.begin(staSsid, staPass);
  return true;
}
bool clockSetCity(int i) {
  if (i < 0 || i >= CITY_COUNT) return false;
  cityIdx = i; preferences.putUChar("city", i); clockApplyTz(); return true;
}
String jsonEsc(const char *s) {
  String r;
  for (; *s; ++s) { if (*s == '"' || *s == '\\') r += '\\'; if ((uint8_t)*s >= 32) r += *s; }
  return r;
}
String clockJson() {
  bool sta = networkReady && WiFi.status() == WL_CONNECTED;
  return "{\"city\":" + String(cityIdx) + ",\"ssid\":\"" + jsonEsc(staSsid) + "\",\"sta\":" + (sta ? "true" : "false") +
         ",\"synced\":" + (clockSynced() ? "true" : "false") + "}";
}
void bigText(const char *s, int x, int y, int size, uint16_t col) {
  canvas.setTextSize(size);
  canvas.setTextColor(rgb(0, 25, 35)); canvas.setCursor(x + 2, y + 2); canvas.print(s);
  canvas.setTextColor(col); canvas.setCursor(x, y); canvas.print(s);
}
void drawClock(uint32_t now) {
  if ((int32_t)(clockShowUntil - now) <= 0) return;
  if (!clockSynced()) {
    bigText("NO TIME", 54, 90, 3, rgb(255, 200, 120));
    bigText(staSsid[0] ? "waiting WiFi" : "set WiFi on phone", staSsid[0] ? 54 : 18, 130, 2, rgb(200, 220, 225));
    return;
  }
  time_t n = time(nullptr); struct tm tm; localtime_r(&n, &tm);
  char hm[8], ds[24];
  snprintf(hm, sizeof hm, "%02d:%02d", tm.tm_hour, tm.tm_min);
  strftime(ds, sizeof ds, "%a %d %b", &tm);
  bigText(hm, 30, 78, 6, rgb(240, 250, 255));
  const char *city = CITIES[cityIdx].name;
  bigText(city, (W - (int)strlen(city) * 12) / 2, 140, 2, rgb(226, 217, 139));
  bigText(ds, (W - (int)strlen(ds) * 12) / 2, 164, 2, rgb(170, 210, 215));
}
