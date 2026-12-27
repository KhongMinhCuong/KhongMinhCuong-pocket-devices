#pragma once
// Drone simulator runtime. Board attitude -> commands -> flight model -> state broadcast to browsers.
// The aquarium and the game never run together: gameStart() stops the feed task, gameStop() restarts it.
#include <esp_http_server.h>
#include "Flight.h"
#include "WsPolicy.h"
#include "Speaker.h"
#include "Maps.h"
#include <lwip/sockets.h>
#include <lwip/tcp.h>
#include "Practice.h"
#include "CompassBus.h"

enum AppMode : uint8_t { MODE_AQUARIUM = 0, MODE_GAME = 1, MODE_COMPASS = 2, MODE_FIELD = 3 };
volatile uint8_t appMode = MODE_AQUARIUM;
bool appModeIsGame() { return appMode == MODE_GAME; }
bool gameWsReady = false;
httpd_handle_t wsServer = nullptr;
TaskHandle_t gameTaskHandle = nullptr;
volatile bool gameRun = false;

struct GameShared {
  volatile uint32_t seq = 0;
  fl::V3 accel; fl::Drone drone; fl::BoardAtt board; fl::Command cmd; float throttle = 0, rate = 0;
  bool calibrated = false; bool plus = false; int gmode = 0;  // gmode: 0 idle, 1 raising, 2 lowering
} gs;
// ---- target practice: the board runs it, the page draws it. The page reports its camera so the lock box is tested against what is on screen ----
pr::Game pgame; volatile float camX = 0, camY = 0, camZ = 0, camYaw = 0; volatile bool camValid = false; volatile bool fireReq = false;
volatile bool practiceOn = true; float practiceZones[6][2]; int practiceZoneN = 0; volatile bool practiceReset = false;
volatile int cityReq = -2;   // -2 none, -1 rule-based countryside, >=0 index into CITIES_DATA
int cityNow = -1;
volatile bool recenterReq = false, gyroCalReq = true, resetReq = false, axesDirty = false;
extern volatile bool plusDownNow;  // debounced PLUS level from the button task (Menu.h)
extern bool menuOpen;
fl::DroneParams dparams;
fl::Axes gaxes;
void loadAxes() {
  int8_t b[4];
  if (preferences.getBytesLength("gax2") == 4) {  // "gax2": earlier saved choices were made against older defaults and are ignored
    preferences.getBytes("gax2", b, 4);
    gaxes.swapXY = b[0] != 0; gaxes.signRoll = b[1] < 0 ? -1 : 1; gaxes.signPitch = b[2] < 0 ? -1 : 1; gaxes.signYaw = b[3] < 0 ? -1 : 1;
  }
}
void saveAxes() {
  int8_t b[4] = {(int8_t)gaxes.swapXY, (int8_t)gaxes.signRoll, (int8_t)gaxes.signPitch, (int8_t)gaxes.signYaw};
  preferences.putBytes("gax2", b, 4);
}
float stickExpo = 1.5f, stickResponse = 12.0f;  // expo: >1 = gentler near centre; response: rad/s of the command smoothing
volatile float gameYawTrust = 1;   // the pilot's yaw gate, for the screen
float yawDeadDeg = 2;   // yaw dead band: the compass lock keeps the yaw true, so it can be small (it was 10 deg while the yaw drifted)
float tiltDeadDeg = 6, tiltFullDeg = 40, pitchFullDeg = 50;   // board tilt that gives the drone its FULL lean (roll max 55 deg, pitch max 70 deg): smaller numbers = less wrist travel, the drone's own limit is unchanged   // board tilt that means full stick: roll / pitch  // dead band (board stays flat enough) / deflection that means full tilt

bool qmiGyroInit() {  // datasheet QMI8658: CTRL2 0x03, CTRL3 0x04, CTRL7 0x08. aFS=010 +-8g, gFS=111 +-2048 dps
  i2cWrite(imuAddr, 0x08, 0x00);
  i2cWrite(imuAddr, 0x03, 0x23);
  i2cWrite(imuAddr, 0x04, 0x73);   // gFS = 111: +-2048 dps (was 110 = 1024): a fast wrist spin above 1024 dps used to be CLIPPED, the lost angle never came back (like a mouse stuck at the screen edge)
  return i2cWrite(imuAddr, 0x08, 0x03);
}
bool qmiRead6(fl::V3 &g, fl::V3 &a) {
  uint8_t b[12];
  if (!i2cRead(imuAddr, 0x35, b, 12)) return false;
  auto s = [&](int i) { return (int16_t)(b[i] | b[i + 1] << 8); };
  a = {s(0) / 4096.0f, s(2) / 4096.0f, s(4) / 4096.0f};
  const float k = 2048.0f / 32768.0f * 3.14159265f / 180.0f;
  g = {s(6) * k, s(8) * k, s(10) * k};
  return true;
}

void gameTask(void *) {
  using namespace fl;
  Ahrs9 &ah = ahrs9; Pilot pilot; BiasEstimator bias; V3 gBias; int still = 0; float magAcc = 0; bool haveRef = false;
  ThrottleGesture gesture; float throttle = 0; bool plusHeld = false;
  V3 accSum;
  uint32_t last = micros(), rateAt = millis(), ticks = 0;
  for (;;) {
    if (!gameRun) { gameTaskHandle = nullptr; vTaskDelete(nullptr); }
    V3 g, a;
    if (!qmiRead6(g, a)) { vTaskDelay(2); continue; }
    uint32_t nowU = micros(); float dt = (nowU - last) * 1e-6f; last = nowU;
    if (dt <= 0 || dt > 0.05f) dt = 0.002f;
    uint32_t nowMs = millis();
    if (gyroCalReq) { bias = BiasEstimator(); still = 0; gyroCalReq = false; gs.calibrated = false; accSum = V3{}; }
    if (!gs.calibrated) {
      bias.add(g);
      if (++still >= 300) { gBias = bias.bias(); gs.calibrated = true; ah.start(accSum * (1.0f / 300), gBias); haveRef = false; }
      accSum = accSum + a;
    } else {
      ah.update(g, a, dt);   // new controller (Control9.h): gyro integrates, accelerometer pins roll / pitch
      magAcc += dt; if (magAcc >= 0.02f) { V3 mi; float st; if (magSample(mi, st)) {
            if (magRec.on) { if (st <= 0.75f || st >= 1.25f) ++magRec.dropStr; else if (fabsf(len(a) - 1.0f) > 0.25f) ++magRec.dropAcc; else if (len(g - ah.bias) > 4.0f) ++magRec.dropSpin; else magRec.fit.add(ah.q, magLastMod, magLastBuiltIn); magRec.t += magAcc; if (magRec.t >= 45.0f) { magRec.on = false; magRec.finished = true; } }
            else if (!soundActive) ah.updateMag(mi, st, magAcc); } magAcc = 0; }   // the compass pins the YAW to the heading saved at calibrate / recentre, about 50 Hz
      // The pose at calibration (or at "recentre") is level with zero yaw, so lying face-up counts as level whatever the sensor mounting
      if (!haveRef || recenterReq) { ah.resetMag(); pilot.ax = gaxes; pilot.recentre(ah.q); haveRef = true; recenterReq = false; }
      pilot.ax = gaxes; BoardAtt b = boardAttitude(ah.qCorrected(), pilot.ref, gaxes, pilot.prevYaw); gs.board = b;
      // Level, not events: a short press can never be lost between two reads, and the menu owns PLUS while it is open
      bool wasHeld = plusHeld; plusHeld = plusDownNow && !menuOpen;
      if (plusHeld && !wasHeld && gs.drone.crashed && gs.drone.crashTime > 1.0f) resetReq = true;  // PLUS after a crash restarts the flight
      gs.plus = plusHeld; gs.gmode = gesture.mode;
      if (cityReq != -2) {   // switch world (done inside the flight task so the physics never reads a half-switched grid)
        int cr = cityReq; cityReq = -2; if (cr >= 0 && !mapLoad(cr)) cr = -1;   // not on FAT / no memory: fall back to the countryside
        cityNow = cr; droneReset(gs.drone);
        if (cr >= 0 && cr < cityCount) { realGrid().h = CITIES_DATA[cr].h; realGrid().n = CITIES_DATA[cr].grid; realGrid().half = CITIES_DATA[cr].half; realGrid().inv = 1.0f / CITIES_DATA[cr].hscale; realGrid().fade = CITIES_DATA[cr].fade;
          gs.drone.pos = {CITIES_DATA[cr].startX, CITIES_DATA[cr].startY, realHeight(CITIES_DATA[cr].startX, CITIES_DATA[cr].startY)}; }
        else realGrid().h = nullptr;
        { obs::Set &S = obs::set();   // buildings of the chosen map are solid; the countryside has none
          if (cr >= 0 && cr < cityCount && CITIES_DATA[cr].nBox > 0) { S.b = (const obs::Box *)CITIES_DATA[cr].box; S.n = CITIES_DATA[cr].nBox; S.cells = CITIES_DATA[cr].cells; S.cell = CITIES_DATA[cr].cell; S.half = CITIES_DATA[cr].half; S.cellStart = CITIES_DATA[cr].cellStart; S.cellItems = CITIES_DATA[cr].cellItems; }
          else { S.b = nullptr; S.n = 0; } }
        pr::resetGame(pgame, millis() | 1); practiceZoneN = 0;
        { const float H = cr >= 0 ? CITIES_DATA[cr].half : 520.0f, f = H * 0.55f; const float zz[6][2] = {{f, f * 0.5f}, {-f, f * 0.8f}, {f * 0.1f, -f}, {-f * 0.7f, -f * 0.6f}, {f * 0.8f, -f * 0.7f}, {-f * 0.2f, f}};
          for (int i = 0; i < 6; ++i) { practiceZones[i][0] = zz[i][0]; practiceZones[i][1] = zz[i][1]; } practiceZoneN = 6; }
        throttle = 0; resetReq = false; }
      if (resetReq) { pr::resetGame(pgame, millis() | 1); droneReset(gs.drone); if (cityNow >= 0) gs.drone.pos = {CITIES_DATA[cityNow].startX, CITIES_DATA[cityNow].startY, realHeight(CITIES_DATA[cityNow].startX, CITIES_DATA[cityNow].startY)}; throttle = 0; resetReq = false; }
      throttle = clampf(throttle + gesture.update(plusHeld, nowMs), 0, 1);
      pilot.unl = dparams.unlimited; pilot.tiltDead = tiltDeadDeg * D2R; pilot.tiltFull = tiltFullDeg * D2R; pilot.pitchFull = pitchFullDeg * D2R; pilot.expo = stickExpo; pilot.resp = stickResponse; pilot.yawDead = yawDeadDeg * D2R;
      Command c = pilot.step(ah.qCorrected(), len(g - ah.bias), dt, dparams);   // roll / pitch (sequential, no blow-up near 90 deg), yaw = twist about the vertical against the saved neutral
      gameYawTrust = pilot.trust;
      c.throttle = throttle; gs.cmd = c; gs.throttle = throttle;
      droneStep(gs.drone, c, dparams, dt);
      // target practice runs every ~10 ms (a 100 Hz step is plenty for targets and tag rounds, and costs 1/5 of the flight loop)
      { static float acc = 0; acc += dt;
        if (acc >= 0.01f) {
          float h = acc; acc = 0;
          if (practiceReset) { practiceReset = false; pr::resetGame(pgame, millis() | 1); }
          const float half = cityNow >= 0 ? CITIES_DATA[cityNow].half : 600.0f;
          pr::Cam cm = camValid ? pr::Cam{{camX, camY, camZ}, camYaw} : pr::chaseCam(gs.drone);
          bool f = fireReq; fireReq = false;
          if (practiceOn) pr::step(pgame, gs.drone, cm, f, h, half, practiceZones, practiceZoneN, [](float x, float y) { return fl::terrainH(x, y); },
                                   [](float x, float y, float z) { return obs::touches(x, y, z, 0.8f, [](float a, float b) { return fl::terrainH(a, b); }); });
        } }
      { // sound model inputs: how hard the rotors work, how fast, how hard it is turning
        const Drone &dr = gs.drone;
        audioMix.throttle = throttle; audioMix.thrust = dr.thrustEff; audioMix.speed = len(dr.vel);
        audioMix.roll = dr.roll; audioMix.pitch = dr.pitch; audioMix.yawRate = fabsf(dr.yawRate);
        float rate = fabsf(dr.rollRate) + fabsf(dr.pitchRate); audioMix.turn = clampf(rate / 2.5f, 0, 1);
        audioMix.crashed = dr.crashed;
      }
    }
    gs.accel = a; gs.seq = gs.seq + 1; ++ticks;
    if (millis() - rateAt > 1000) { gs.rate = ticks * 1000.0f / (millis() - rateAt); ticks = 0; rateAt = millis(); }
    { // fixed-deadline pacing: a long tick (practice step, WiFi) is paid back by the short ticks after it, so the mean rate holds
      static uint32_t next = 0; uint32_t nu = micros(); if (!next) next = nu; next += 1700;
      if ((int32_t)(next - nu) > 0) delayMicroseconds(next - nu); else if ((int32_t)(nu - next) > 4000) next = nu; }
    if ((ticks & 15) == 0) vTaskDelay(1);
  }
}

esp_err_t wsHandler(httpd_req_t *req) {
  if (req->method == HTTP_GET) return ESP_OK;  // handshake
  httpd_ws_frame_t f = {}; uint8_t buf[64] = {}; f.payload = buf;
  if (httpd_ws_recv_frame(req, &f, 63) != ESP_OK) return ESP_FAIL;
  if (f.type == HTTPD_WS_TYPE_TEXT && f.len) {
    buf[f.len] = 0;
    if (!strcmp((char *)buf, "recenter")) recenterReq = true;
    else if (!strcmp((char *)buf, "gyrocal")) gyroCalReq = true;
    else if (!strcmp((char *)buf, "reset")) resetReq = true;
    else if (!strcmp((char *)buf, "swap")) { gaxes.swapXY = !gaxes.swapXY; axesDirty = true; }
    else if (!strcmp((char *)buf, "flipRoll")) { gaxes.signRoll = -gaxes.signRoll; axesDirty = true; }
    else if (!strcmp((char *)buf, "flipPitch")) { gaxes.signPitch = -gaxes.signPitch; axesDirty = true; }
    else if (!strcmp((char *)buf, "flipYaw")) { gaxes.signYaw = -gaxes.signYaw; axesDirty = true; }
    else if (!strncmp((char *)buf, "city:", 5)) { int k = -1; if (strcmp((char *)buf + 5, "rural")) for (int i = 0; i < cityCount; ++i) if (!strcmp((char *)buf + 5, CITIES_DATA[i].slug)) k = i; cityReq = k; }
    else if (!strncmp((char *)buf, "cam:", 4)) { float a, b, c2, d2; if (sscanf((char *)buf + 4, "%f,%f,%f,%f", &a, &b, &c2, &d2) == 4) { camX = a; camY = b; camZ = c2; camYaw = d2; camValid = true; } }   // the page's chase camera: x,y,z,yaw
    else if (!strncmp((char *)buf, "unl:", 4)) { dparams.unlimited = buf[4] == '1'; Serial.printf("GAME no angle limit %s\n", dparams.unlimited ? "ON" : "off"); }
    else if (!strcmp((char *)buf, "fire")) fireReq = true;
    else if (!strncmp((char *)buf, "bang:", 5)) { int lv = atoi((char *)buf + 5); if (lv > 0) { static uint8_t nb = 0; synth.bangReq[nb++ & 3] = au::clampf(lv / 100.0f, 0.05f, 1.0f); } }   // a firework burst from the page (level 0..100)
    else if (!strcmp((char *)buf, "sound:board")) soundToBoard = true;
    else if (!strcmp((char *)buf, "sound:web")) soundToBoard = false;
  }
  return ESP_OK;
}
// ---- Broadcast: runs in its own task so a stuck client can never freeze the screen or the buttons ----
char wsMsg[1500]; volatile size_t wsMsgLen = 0; volatile uint32_t wsMsgSeq = 0;
ClientHealth wsHealth[16]; int wsHealthFd[16];
bool socketWritable(int fd) {
  fd_set w; FD_ZERO(&w); FD_SET(fd, &w); struct timeval tv = {0, 0};
  return lwip_select(fd + 1, nullptr, &w, nullptr, &tv) > 0 && FD_ISSET(fd, &w);
}
ClientHealth &healthOf(int fd) {
  for (int i = 0; i < 16; ++i) if (wsHealthFd[i] == fd) return wsHealth[i];
  for (int i = 0; i < 16; ++i) if (wsHealthFd[i] == 0) { wsHealthFd[i] = fd; wsHealth[i] = ClientHealth(); return wsHealth[i]; }
  return wsHealth[0];
}
void wsSendAll() {
  if (!wsServer) return;
  size_t cnt = 8; int fds[8];
  if (httpd_get_client_list(wsServer, &cnt, fds) != ESP_OK) return;
  uint32_t now = millis();
  for (int i = 0; i < 16; ++i) if (wsHealthFd[i]) { bool live = false; for (size_t k = 0; k < cnt; ++k) if (fds[k] == wsHealthFd[i]) live = true; if (!live) wsHealthFd[i] = 0; }
  for (size_t i = 0; i < cnt; ++i) {
    if (httpd_ws_get_fd_info(wsServer, fds[i]) != HTTPD_WS_CLIENT_WEBSOCKET) continue;
    SendAction act = decideSend(socketWritable(fds[i]), now, healthOf(fds[i]));
    if (act == SendAction::Close) { httpd_sess_trigger_close(wsServer, fds[i]); Serial.println("GAME_WS dropped a client that stopped responding"); continue; }
    if (act == SendAction::Skip) continue;
    { static int nodelayFd[16]; bool seen = false; for (int k = 0; k < 16; ++k) if (nodelayFd[k] == fds[i]) seen = true;   // Nagle batches small packets behind delayed ACKs: bursts, then gaps. Turn it off once per socket.
      if (!seen) { int one = 1; lwip_setsockopt(fds[i], IPPROTO_TCP, TCP_NODELAY, &one, sizeof one); for (int k = 0; k < 16; ++k) if (!nodelayFd[k]) { nodelayFd[k] = fds[i]; break; } } }
    httpd_ws_frame_t f = {}; f.type = HTTPD_WS_TYPE_TEXT; f.payload = (uint8_t *)wsMsg; f.len = wsMsgLen;
    httpd_ws_send_frame_async(wsServer, fds[i], &f);
  }
}
TaskHandle_t wsTaskHandle = nullptr;
void wsTask(void *) {
  uint32_t seen = 0;
  for (;;) {
    if (!gameRun) { wsTaskHandle = nullptr; vTaskDelete(nullptr); }
    if (wsMsgSeq != seen) { seen = wsMsgSeq; wsSendAll(); }
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}
void wsBroadcast(const char *msg, size_t n) {  // called from the frame loop: copy and return at once
  if (n >= sizeof wsMsg) return;
  memcpy(wsMsg, msg, n); wsMsgLen = n; wsMsgSeq = wsMsgSeq + 1;
}
extern const char GAME_PAGE[];
esp_err_t gamePageHandler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html; charset=utf-8");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, GAME_PAGE, HTTPD_RESP_USE_STRLEN);
}
esp_err_t cityHandler(httpd_req_t *req) {   // GET /city/<slug>.json  (gzip file from FAT, sent in chunks)
  const char *u = req->uri + 6; char slug[24] = {}; for (int i = 0; i < 23 && u[i] && u[i] != '.' && u[i] != '?'; ++i) slug[i] = u[i];
  for (int i = 0; i < cityCount; ++i) if (!strcmp(slug, CITIES_DATA[i].slug)) {
    File f = FFat.open(String("/maps/") + slug + ".json.gz"); if (!f) break;
    httpd_resp_set_type(req, "application/json"); httpd_resp_set_hdr(req, "Content-Encoding", "gzip"); httpd_resp_set_hdr(req, "Cache-Control", "no-cache");   // always revalidate: a map updated on the board must not be hidden by a day-old copy in the phone
    static uint8_t chunk[2048]; size_t n;
    while ((n = f.read(chunk, sizeof chunk)) > 0) if (httpd_resp_send_chunk(req, (const char *)chunk, n) != ESP_OK) return ESP_FAIL;
    return httpd_resp_send_chunk(req, nullptr, 0); }
  return httpd_resp_send_404(req);
}
void gameServerStart() {
  if (wsServer) return;
  if (!networkReady) { static bool said = false; if (!said) { said = true; Serial.println("GAME_WS_WAIT hotspot not up yet"); } return; }   // httpd_start asserts when the network stack is not up (WiFi off)
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.uri_match_fn = httpd_uri_match_wildcard; cfg.max_uri_handlers = 8;
  cfg.server_port = 8080; cfg.ctrl_port = 32769; cfg.max_open_sockets = 5; cfg.lru_purge_enable = true;
  cfg.core_id = 0; cfg.stack_size = 6144; cfg.send_wait_timeout = 1; cfg.recv_wait_timeout = 2; cfg.keep_alive_enable = true; cfg.keep_alive_idle = 3; cfg.keep_alive_interval = 1; cfg.keep_alive_count = 2;
  if (httpd_start(&wsServer, &cfg) != ESP_OK) { wsServer = nullptr; Serial.println("GAME_WS_START_FAILED"); return; }
  httpd_uri_t page = {.uri = "/", .method = HTTP_GET, .handler = gamePageHandler, .user_ctx = nullptr};
  httpd_uri_t ws = {.uri = "/ws", .method = HTTP_GET, .handler = wsHandler, .user_ctx = nullptr, .is_websocket = true};
  httpd_register_uri_handler(wsServer, &page);
  httpd_uri_t city = {.uri = "/city/*", .method = HTTP_GET, .handler = cityHandler, .user_ctx = nullptr};
  httpd_register_uri_handler(wsServer, &city);
  httpd_register_uri_handler(wsServer, &ws);
  gameWsReady = true;
}
void gameServerStop() { if (wsServer) { httpd_stop(wsServer); wsServer = nullptr; gameWsReady = false; } }

void gameStart() {
  if (appMode != MODE_AQUARIUM) return;
  if (feedTaskHandle) { vTaskDelete(feedTaskHandle); feedTaskHandle = nullptr; }
  if (micOk) { mic.end(); micOk = false; }
  loadAxes();
  mapsScan();   // which maps are on the FAT
  speakerStart();
  pr::resetGame(pgame, millis() | 1); { const float f = 520.0f * 0.55f; const float zz[6][2] = {{f, f * 0.5f}, {-f, f * 0.8f}, {f * 0.1f, -f}, {-f * 0.7f, -f * 0.6f}, {f * 0.8f, -f * 0.7f}, {-f * 0.2f, f}}; for (int i = 0; i < 6; ++i) { practiceZones[i][0] = zz[i][0]; practiceZones[i][1] = zz[i][1]; } practiceZoneN = 6; }
  dparams.unlimited = false;   // always off at the start of a game; the page sets it again when it connects
  appMode = MODE_GAME; gameRun = true; gyroCalReq = true; recenterReq = false; resetReq = true;
  if (!imuOk) { i2cUnstick(); imuOk = imuInit(); }   // it may have failed at boot: try again now instead of staying without a flight loop
  imuOk = imuOk && qmiGyroInit();
  Wire.setClock(1000000);   // ponytail: the 12-byte IMU read costs ~700 us at 400 kHz; if IMU/mag errors appear go back to 400000. gameStop() restores 400k below
  magLoad(); magInit();   // the compass is optional: with no module on the bus everything runs as before
  if (imuOk && !gameTaskHandle) xTaskCreatePinnedToCore(gameTask, "game", 4096, nullptr, 3, &gameTaskHandle, 0);   // core 0. NOT core 1: the Arduino loop() (screen drawing + SPI push) runs on core 1, a busy 500 Hz task there starves it and the refresh rate collapses
  if (!networkReady) { networkWanted = true; preferences.putBool("wifiEnabled", true); }   // the game needs the hotspot: turn it on, loop() starts it
  gameServerStart();
  if (!wsTaskHandle) xTaskCreatePinnedToCore(wsTask, "wsout", 4096, nullptr, 2, &wsTaskHandle, 0);
  Serial.printf("GAME_START imu=%d ws=%d\n", imuOk, gameWsReady);
}
void gameStop() {
  if (appMode == MODE_AQUARIUM) return;
  gameRun = false;
  for (int i = 0; i < 40 && (wsTaskHandle || gameTaskHandle); ++i) delay(10);   // let both tasks end before the server they use goes away
  gameServerStop();
  Wire.setClock(400000);   // after the game task ended
  appMode = MODE_AQUARIUM;
  speakerStop();
  imuInit();  // restore the tap-detection accel config
  micOk = micInit();
  if (imuOk || micOk) xTaskCreatePinnedToCore(feedTask, "feed", 4096, nullptr, 2, &feedTaskHandle, 0);
  Serial.println("GAME_STOP");
}
// ---- Compass test app: no flight task, no Wi-Fi. The screen shows the board's bearing (see compassFrame in PocketReef.ino) to compare with a phone compass ----
volatile bool compassHold = false;   // PLUS freezes the shown reading so it can be read next to the phone
void compassStart() {
  if (appMode != MODE_AQUARIUM) return;
  if (feedTaskHandle) { vTaskDelete(feedTaskHandle); feedTaskHandle = nullptr; }
  if (micOk) { mic.end(); micOk = false; }
  loadAxes(); imuOk = imuOk && qmiGyroInit(); magLoad(); magInit(); compassHold = false; appMode = MODE_COMPASS;
  Serial.printf("COMPASS_START imu=%d chip=%d cal=%d\n", imuOk, (int)magChip, (int)magCal.valid);
}
void compassStop() {
  if (appMode != MODE_COMPASS) return;
  appMode = MODE_AQUARIUM; imuInit(); micOk = micInit();
  if (imuOk || micOk) xTaskCreatePinnedToCore(feedTask, "feed", 4096, nullptr, 2, &feedTaskHandle, 0);
  Serial.println("COMPASS_STOP");
}
// ---- Field meter app: shows the magnetic field the compass chip sees, in uT, with a rolling graph and the worst values seen. It runs without the flight loop, Wi-Fi or the speaker, so a reading
// here is the chip alone. Use it to find what disturbs the compass (a speaker, a phone, a magnet, your own hand) and how big a disturbance has to be before it matters.
volatile bool fieldHold = false;
void fieldStart() {
  if (appMode != MODE_AQUARIUM) return;
  if (feedTaskHandle) { vTaskDelete(feedTaskHandle); feedTaskHandle = nullptr; }
  if (micOk) { mic.end(); micOk = false; }
  magLoad(); magInit(); fieldHold = false; appMode = MODE_FIELD;
  Serial.printf("FIELD_START chip=%d cal=%d\n", (int)magChip, (int)magCal.valid);
}
void fieldStop() {
  if (appMode != MODE_FIELD) return;
  appMode = MODE_AQUARIUM; imuInit(); micOk = micInit();
  if (imuOk || micOk) xTaskCreatePinnedToCore(feedTask, "feed", 4096, nullptr, 2, &feedTaskHandle, 0);
  Serial.println("FIELD_STOP");
}
void gamePrintStat() {
  Serial.printf("accel=(%.2f %.2f %.2f) g  signs roll=%d pitch=%d yaw=%d\n", gs.accel.x, gs.accel.y, gs.accel.z, gaxes.signRoll, gaxes.signPitch, gaxes.signYaw);
  Serial.printf("DRONE rate=%.0fHz cal=%d roll=%.1f pitch=%.1f yaw=%.1f thr=%.2f pos=(%.1f %.1f %.1f) crashed=%d\n", gs.rate, gs.calibrated,
                gs.board.roll * 57.3f, gs.board.pitch * 57.3f, gs.board.yaw * 57.3f, gs.throttle, gs.drone.pos.x, gs.drone.pos.y, gs.drone.pos.z, gs.drone.crashed);
}
void setGameStick(float e, float r) { stickExpo = e; stickResponse = r; Serial.printf("stick expo %.2f response %.1f\n", e, r); }
void setGamePitch(float maxDeg, float fullDeg) { dparams.maxPitch = maxDeg * fl::D2R; pitchFullDeg = fullDeg; Serial.printf("pitch max %.0f deg, full stick at %.0f deg board tilt\n", maxDeg, fullDeg); }
void setGameDead(float dz, float full) { tiltDeadDeg = dz; tiltFullDeg = full; Serial.printf("tilt dead band %.1f deg, full at %.1f deg\n", dz, full); }
