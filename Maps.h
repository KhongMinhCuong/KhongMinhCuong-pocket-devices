#pragma once
// Drone maps live in the FAT partition (/maps/<slug>.bin + <slug>.json.gz), not in the firmware.
// Choosing a map reads its .bin into PSRAM once (about 160 KB .. 1 MB); the flight physics then reads it from there.
// Files come from GitHub: menu "Update maps" (OtaUpdate.h). They survive a firmware update.
#include <FFat.h>
#pragma pack(push, 1)
struct CityFile { char magic[4], slug[24], name[32]; int32_t grid; float half, startX, startY, hscale; int32_t nBox, cells; float cell; int32_t nCS, nCI; float fade; };   // 104 bytes, tools/pack_city_bin.py
#pragma pack(pop)
static_assert(sizeof(CityFile) == 104, "must match tools/pack_city_bin.py");
struct CityHeights { char slug[24], name[32]; int grid; float half, startX, startY, hscale, fade; const int16_t *h; int nBox; const float *box; int cells; float cell; const uint16_t *cellStart, *cellItems; };
constexpr int CITY_MAX = 8;
CityHeights CITIES_DATA[CITY_MAX];   // filled by mapsScan (header only); the pointers are set by mapLoad
int cityCount = 0, mapLoaded = -1;   // mapLoaded: index whose data is in PSRAM
uint8_t *mapBuf = nullptr;
bool ffatOk = false;

bool mapsMount(bool format = false) { if (!ffatOk) ffatOk = FFat.begin(format, "/ffat", 5, "ffat"); return ffatOk; }
void mapsScan() {   // reads every /maps/*.bin header: a few bytes each
  cityCount = 0; if (!mapsMount()) { Serial.println("MAPS no FAT (menu: Update maps)"); return; }
  File d = FFat.open("/maps"); if (!d || !d.isDirectory()) { Serial.println("MAPS none (menu: Update maps)"); return; }
  for (File f = d.openNextFile(); f && cityCount < CITY_MAX; f = d.openNextFile()) {
    String n = f.name(); CityFile h;
    if (!n.endsWith(".bin") || f.read((uint8_t *)&h, sizeof h) != sizeof h || memcmp(h.magic, "PRC1", 4)) continue;
    CityHeights &c = CITIES_DATA[cityCount++]; c = CityHeights();
    memcpy(c.slug, h.slug, 24); c.slug[23] = 0; memcpy(c.name, h.name, 32); c.name[31] = 0; c.grid = h.grid; c.half = h.half; c.startX = h.startX; c.startY = h.startY; c.hscale = h.hscale >= 1.0f ? h.hscale : 1.0f; c.fade = h.fade > 0 ? h.fade : 0; c.nBox = h.nBox; c.cells = h.cells; c.cell = h.cell;
  }
  Serial.printf("MAPS %d found\n", cityCount);
}
bool mapLoad(int i) {   // call from the flight task: nothing reads the old pointers while they change
  if (i < 0 || i >= cityCount) return false;
  if (i == mapLoaded) return true;
  uint32_t t0 = millis(); mapLoaded = -1; CityHeights &c = CITIES_DATA[i]; c.h = nullptr; c.box = nullptr; c.cellStart = c.cellItems = nullptr;
  free(mapBuf); mapBuf = nullptr;
  File f = FFat.open(String("/maps/") + c.slug + ".bin"); if (!f) return false;
  size_t n = f.size(); mapBuf = (uint8_t *)(psramFound() ? ps_malloc(n) : malloc(n));
  if (!mapBuf) { Serial.printf("MAPS no memory for %u bytes\n", (unsigned)n); return false; }
  if (f.read(mapBuf, n) != n) { free(mapBuf); mapBuf = nullptr; return false; }
  CityFile h; memcpy(&h, mapBuf, sizeof h);
  size_t hb = ((size_t)h.grid * h.grid * 2 + 3) & ~(size_t)3, o = sizeof h;
  if (o + hb + 28 * (size_t)h.nBox + 2 * ((size_t)h.nCS + h.nCI) > n) { free(mapBuf); mapBuf = nullptr; Serial.println("MAPS file too short"); return false; }
  c.h = (const int16_t *)(mapBuf + o); o += hb;
  c.box = (const float *)(mapBuf + o); o += 28 * (size_t)h.nBox;
  c.cellStart = (const uint16_t *)(mapBuf + o); o += 2 * (size_t)h.nCS; c.cellItems = (const uint16_t *)(mapBuf + o);
  mapLoaded = i; Serial.printf("MAPS loaded %s: %u KB into %s in %lu ms\n", c.slug, (unsigned)(n / 1024), psramFound() ? "PSRAM" : "RAM", (unsigned long)(millis() - t0));
  return true;
}
