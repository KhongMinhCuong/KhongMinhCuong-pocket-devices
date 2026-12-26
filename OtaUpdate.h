#pragma once
// Firmware update from GitHub (needs the home Wi-Fi + NTP clock: TLS checks certificate dates).
// Menu -> "Update FW": reads version.txt, compares with this build, downloads the .bin into the other OTA slot, reboots.
// Publish a new build with tools/release_firmware.sh, then commit + push the firmware/ folder.
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <NetworkClientSecure.h>
#include "Maps.h"
#define FW_BASE "https://raw.githubusercontent.com/KhongMinhCuong/KhongMinhCuong-pocket-devices/main/firmware/PocketReef/"
// tools/release_firmware.sh greps this marker out of the .bin to write version.txt; the device compares what follows "PRBUILD:"
const char FW_BUILD[] = "PRBUILD:" __DATE__ " " __TIME__;

void otaScreen(const char *l1, const char *l2 = "", int pct = -1) {
  canvas.fillScreen(rgb(8, 18, 28));
  canvas.setTextSize(2); canvas.setTextColor(rgb(226, 217, 139)); canvas.setCursor(30, 40); canvas.print("UPDATE FW");
  canvas.setTextColor(ST77XX_WHITE); canvas.setCursor(20, 90); canvas.print(l1);
  canvas.setTextSize(1); canvas.setTextColor(rgb(150, 190, 195)); canvas.setCursor(20, 120); canvas.print(l2);
  if (pct >= 0) { canvas.drawRect(20, 150, 200, 16, rgb(120, 150, 155)); canvas.fillRect(22, 152, 196 * pct / 100, 12, rgb(110, 200, 140)); }
  screen.drawRGBBitmap(0, 0, canvas.getBuffer(), W, H);
}
void otaFail(const char *a, const char *b = "") { otaScreen(a, b); delay(3000); }

void otaUpdate() {
  if (!clockWantsSta()) return otaFail("No home WiFi", "set it on the phone page");
  if (WiFi.status() != WL_CONNECTED) return otaFail("No internet", "WiFi not connected");
  if (!clockSynced()) return otaFail("Clock not synced", "wait a few seconds");
  if (appMode == MODE_GAME) gameStop(); else if (appMode == MODE_COMPASS) compassStop(); else if (appMode == MODE_FIELD) fieldStop();   // free heap + CPU for TLS
  otaScreen("Checking...");
  NetworkClientSecure tls; tls.useBuiltinCACertBundle(); tls.setTimeout(15);
  String remote;
  { HTTPClient http; http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS); http.setTimeout(15000);
    if (!http.begin(tls, FW_BASE "version.txt")) return otaFail("Bad URL");
    int code = http.GET();
    if (code != 200) { char m[24]; snprintf(m, sizeof m, "HTTP %d", code); http.end(); return otaFail("Server error", m); }
    remote = http.getString(); http.end(); }
  remote.trim();
  if (remote == (FW_BUILD + 8)) return otaFail("Up to date", remote.c_str());
  otaScreen("Downloading...", remote.c_str(), 0);
  httpUpdate.rebootOnUpdate(true);
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  httpUpdate.onProgress([](int cur, int total) { static int last = -1; int p = total > 0 ? (int)((int64_t)cur * 100 / total) : 0; if (p != last) { last = p; otaScreen("Downloading...", "do not power off", p); } });
  t_httpUpdate_return r = httpUpdate.update(tls, FW_BASE "PocketReef.bin");   // success reboots inside; only failures return
  if (r == HTTP_UPDATE_NO_UPDATES) otaFail("Up to date");
  else otaFail("Update failed", httpUpdate.getLastErrorString().c_str());
}

// Menu -> "Update maps": downloads maps/index.txt, then every <slug>.bin and <slug>.json.gz into FAT /maps (a temp name first, so a cut connection never leaves half a map).
bool otaGet(NetworkClientSecure &tls, const String &name, File &out) {
  for (int t = 0; t < 3; ++t) {   // raw.githubusercontent.com answers 503 now and then
    HTTPClient http; http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS); http.setTimeout(20000);
    if (!http.begin(tls, String(FW_BASE "maps/") + name)) return false;
    int code = http.GET(); bool ok = code == 200 && http.writeToStream(&out) == (size_t)http.getSize(); http.end();
    if (ok) return true; if (code > 0 && code < 500) return false; out.seek(0); delay(1500);
  }
  return false;
}
void mapsUpdate() {
  if (!clockWantsSta()) return otaFail("No home WiFi", "set it on the phone page");
  if (WiFi.status() != WL_CONNECTED) return otaFail("No internet", "WiFi not connected");
  if (!clockSynced()) return otaFail("Clock not synced", "wait a few seconds");
  if (appMode == MODE_GAME) gameStop(); else if (appMode == MODE_COMPASS) compassStop(); else if (appMode == MODE_FIELD) fieldStop();
  if (!mapsMount(true)) return otaFail("FAT unavailable", "partition scheme?");
  otaScreen("Maps: list..."); FFat.mkdir("/maps");
  NetworkClientSecure tls; tls.useBuiltinCACertBundle(); tls.setTimeout(20);
  String list; { HTTPClient http; http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS); http.setTimeout(15000);
    if (!http.begin(tls, FW_BASE "maps/index.txt")) return otaFail("Bad URL"); int c = http.GET(); if (c == 200) list = http.getString(); http.end();
    if (c != 200) { char m[24]; snprintf(m, sizeof m, "HTTP %d", c); return otaFail("No maps list", m); } }
  int total = 0, done = 0; for (int i = 0; i < (int)list.length(); ++i) if (list[i] == '\n') ++total;
  free(mapBuf); mapBuf = nullptr; mapLoaded = -1;   // the open map is about to be replaced
  for (int p = 0; p < (int)list.length();) {
    int e = list.indexOf('\n', p); if (e < 0) e = list.length(); String slug = list.substring(p, e); slug.trim(); p = e + 1; if (!slug.length()) continue;
    for (const char *ext : {".bin", ".json.gz"}) {
      char m[40]; snprintf(m, sizeof m, "%s%s", slug.c_str(), ext); otaScreen("Downloading maps", m, total ? done * 100 / (2 * total) : 0);
      String tmp = "/maps/tmp", dst = String("/maps/") + slug + ext;
      File f = FFat.open(tmp, FILE_WRITE); if (!f) return otaFail("FAT write failed", m);
      bool ok = otaGet(tls, slug + ext, f); f.close();
      if (!ok) { FFat.remove(tmp); return otaFail("Download failed", m); }
      FFat.remove(dst); FFat.rename(tmp, dst); ++done;
    }
  }
  mapsScan(); char m[32]; snprintf(m, sizeof m, "%d maps ready", cityCount); otaFail("Maps updated", m);
}
