#include <NimBLEDevice.h>
#include <SD.h>
#include <esp_now.h>

const int PIN_SPEAKER = 26, PIN_BOOT = 0, SD_CS = 5, SD_SCK = 18, SD_MISO = 19, SD_MOSI = 23;
const int CH_SOUND = 0, CH_R = 2, CH_G = 3, CH_B = 4;
void splashStart();
uint8_t setVol = 1;
bool setGlow = true, screenOff = false, sdOk = false;

struct Note { uint16_t hz, ms; };
const Note S_PURR[] = {{170, 70}, {0, 50}, {170, 70}, {0, 50}, {190, 70}, {0, 50}, {170, 90}, {0, 0}};
const Note S_HAPPY[] = {{880, 70}, {1175, 70}, {1568, 110}, {0, 0}};
const Note S_DONE[] = {{784, 90}, {988, 90}, {1319, 160}, {0, 0}};
const Note S_ASK[] = {{988, 90}, {0, 60}, {1319, 130}, {0, 0}};
const Note S_FRIEND[] = {{1047, 80}, {1319, 80}, {1047, 80}, {1568, 140}, {0, 0}};
const uint16_t DUTY[4] = {0, 10, 48, 300};
const Note *tune = nullptr;
uint32_t tuneT = 0;
void note() {
  if (!tune->ms) { tune = nullptr; ledcWrite(CH_SOUND, 0); return; }
  if (tune->hz) { ledcWriteTone(CH_SOUND, tune->hz); ledcWrite(CH_SOUND, DUTY[setVol]); } else ledcWrite(CH_SOUND, 0);
  tuneT = millis() + tune->ms;
}
void play(const Note *t) {
  if (!setVol || pet.s.lightsOff || screenOff || tune) return;
  tune = t; note();
}
void updateSound(uint32_t now) { if (tune && (int32_t)(now - tuneT) >= 0) { tune++; note(); } }

void glow(int r, int g, int b) {
  static int was[3] = {-1, -1, -1};
  const int v[3] = {r, g, b}, ch[3] = {CH_R, CH_G, CH_B};
  for (int i = 0; i < 3; i++) if (v[i] != was[i]) { ledcWrite(ch[i], 255 - v[i]); was[i] = v[i]; }
}
void updateGlow(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 40) return;
  last = now;
  if (!setGlow || screenOff || pet.s.lightsOff) { glow(0, 0, 0); return; }
  if (pet.claude == C_WORKING) glow(18, 6, 42);
  else if (pet.claude == C_WAITING) glow(56, 27, 0);
  else if (pet.claude == C_ERROR) glow(40, 10, 16);
  else glow(0, 0, 0);
}

void updateButton(uint32_t now) {
  static uint32_t since = 0, quiet = 0, offAt = 0;
  static bool held = false, longDone = false;
  bool down = digitalRead(PIN_BOOT) == LOW;
  if (down && !held && now - quiet > 400) { held = true; since = now; longDone = false; }
  if (down && held && !longDone && now - since > 3000) {
    longDone = true; screenOff = false;
    if (wifiState != WF_SETUP) wifiSetup();
    menu = M_WIFI;
  }
  if (!down && held) {
    held = false; quiet = now;
    if (!longDone && now - since > 80) { screenOff = !screenOff; offAt = now; if (!screenOff) splashStart(); }
  }
  static uint8_t pressed = 0;
  pressed = finger.down ? min<int>(pressed + 1, 50) : 0;
  static bool armed = false;
  if (!screenOff) armed = false; else if (!finger.down && now - offAt > 500) armed = true;
  if (screenOff && armed && pressed >= 7) { screenOff = false; splashStart(); }
}

template <class F> bool sdSession(F fn) {
  touchSpi.end(); touchSpi.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  bool ok = SD.begin(SD_CS, touchSpi, 4000000);
  if (ok) { fn(); SD.end(); }
  touchSpi.end(); touchSpi.begin(T_CLK, T_MISO, T_MOSI, T_CS);
  return sdOk = ok;
}
void sdBackup() {
  sdSession([]() {
    SD.mkdir("/ilun");
    File f = SD.open("/ilun/compagnon.bin", FILE_WRITE);
    if (f) { f.write((const uint8_t *)&pet.s, sizeof(Saved)); f.close(); }
  });
}
bool sdRestore(Saved &d) {
  bool got = false;
  sdSession([&]() {
    File f = SD.open("/ilun/compagnon.bin");
    if (f) { got = f.size() == sizeof(Saved) && f.read((uint8_t *)&d, sizeof(Saved)) == sizeof(Saved) && d.v == 5; f.close(); }
  });
  return got;
}
void updateSd(uint32_t now) {
  static uint32_t last = 0;
  static bool first = true;
  if (first && now > 60000) { first = false; last = now; sdBackup(); return; }
  if (first || now - last < (sdOk ? 600000UL : 1800000UL) || game.type != G_NONE || finger.down) return;
  last = now; sdBackup();
}

struct Packet { char magic[4]; uint8_t kind, stage; uint8_t to[6]; char name[12]; uint32_t sheet; uint16_t pal[16]; };
enum : uint8_t { N_HELLO, N_ASK, N_YES, N_NO, N_IDLE = 255 };
struct Peer { uint8_t mac[6]; char name[13]; uint32_t seen; };
const uint8_t EVERYONE[6] = {255, 255, 255, 255, 255, 255};
Peer peers[4] = {};
char friends[4][13] = {};
uint8_t myMac[6];
volatile uint8_t gotKind = N_IDLE;
Packet got;
uint8_t gotMac[6];
struct { uint8_t mac[6]; char name[13]; uint32_t until; } asking = {};
uint32_t nextFriend = 0;
bool nowUp = false;
uint32_t sheetId() { return pgm_read_dword(&SPR_AT[SPR_COUNT - 1]) * 31 + SPR_COUNT; }
bool alive(const Peer &q) { return q.seen && millis() - q.seen < 60000; }
int nearCount() { int n = 0; for (const Peer &q : peers) n += alive(q); return n; }
bool canTrip() { return pet.has(I_CRATE) && canRoam(); }
void onNow(const uint8_t *mac, const uint8_t *data, int len) {
  if (len != sizeof(Packet) || memcmp(data, "ILN2", 4)) return;
  const Packet *p = (const Packet *)data;
  if (p->kind == N_HELLO) {
    Peer *slot = &peers[0];
    for (Peer &q : peers) { if (!memcmp(q.mac, mac, 6)) { slot = &q; break; } if (q.seen < slot->seen) slot = &q; }
    memcpy(slot->mac, mac, 6); memcpy(slot->name, p->name, 12); slot->name[12] = 0; slot->seen = millis() | 1;
  } else if (!memcmp(p->to, myMac, 6) && gotKind == N_IDLE) { memcpy(&got, p, sizeof(got)); memcpy(gotMac, mac, 6); gotKind = p->kind; }
}
void nowSend(uint8_t kind, const uint8_t *to = EVERYONE) {
  Packet p = {{'I', 'L', 'N', '2'}, kind, (uint8_t)pet.stage(), {}, "", sheetId(), {}};
  memcpy(p.to, to, 6); strncpy(p.name, myName, sizeof(p.name)); memcpy(p.pal, catPal, sizeof(p.pal));
  esp_now_send(EVERYONE, (const uint8_t *)&p, sizeof(p));
}
bool calm() { return pet.act != A_SLEEP && !pet.busy() && visit.kind == V_NONE && !pet.wantVisit && game.type == G_NONE && menu == M_NONE && !pet.s.lightsOff && couch == 0 && !wake; }
void befriend(const char *name) {
  char list[4][13] = {};
  int n = 0;
  strlcpy(list[n++], name, 13);
  for (const auto &f : friends) if (f[0] && strcmp(f, name) && n < 4) strlcpy(list[n++], f, 13);
  memcpy(friends, list, sizeof(friends));
  prefs.putBytes("friends", friends, sizeof(friends));
}
bool goVisit(const Peer &q) {
  static char line[44];
  if (!pet.has(I_CRATE) || !calm() || asking.until) return false;
  memcpy(asking.mac, q.mac, 6); strlcpy(asking.name, q.name, 13); asking.until = (millis() + 3000) | 1;
  nowSend(N_ASK, q.mac);
  snprintf(line, sizeof(line), "Je vais voir %s ?", q.name); pet.say(line, 2);
  return true;
}
void tripsTap(int x, int y) {
  int i = (y - 50) / 22, row = 0;
  menu = M_NONE;
  if (x < 36 || x > 284 || y < 50) return;
  for (const Peer &q : peers) if (alive(q) && row++ == i) { goVisit(q); return; }
}
void updateFriends(uint32_t now) {
  static wifi_mode_t mode = WIFI_MODE_NULL;
  static uint32_t lastHello = 0;
  static uint8_t trips = 0, guests = 0;
  static char line[44];
  if (WiFi.getMode() == WIFI_MODE_NULL && wifiState == WF_OFF) WiFi.mode(WIFI_STA);
  if (WiFi.getMode() != mode) {
    mode = WiFi.getMode();
    if (nowUp) esp_now_deinit();
    nowUp = mode != WIFI_MODE_NULL && esp_now_init() == ESP_OK;
    if (nowUp) {
      esp_now_peer_info_t all = {};
      memcpy(all.peer_addr, EVERYONE, 6);
      esp_now_add_peer(&all);
      esp_now_register_recv_cb(onNow);
      WiFi.macAddress(myMac);
    }
  }
  if (trip.done) {
    befriend(trip.peer);
    pet.s.moo = clampf(pet.s.moo + (trip.done == 1 ? 10 : 8));
    if (trip.done == 1) { pet.s.bond = clampf(pet.s.bond + 1); if (trips < 3) { trips++; pet.earn(10); } }
    else if (guests < 3) { guests++; pet.earn(5); }
    trip.done = 0;
  }
  if (!nowUp) return;
  if (now - lastHello > 15000) { lastHello = now; nowSend(N_HELLO); }
  if (gotKind != N_IDLE) {
    uint8_t kind = gotKind;
    if (kind == N_ASK) {
      if (calm()) {
        memcpy(trip.peer, got.name, 12); trip.peer[12] = 0;
        trip.stage = min<uint8_t>(got.stage, SPR_COUNT / SPR_STAGE - 1); trip.same = got.sheet == sheetId();
        memcpy(trip.pal, got.pal, sizeof(trip.pal)); trip.x = -90; trip.textT = 0;
        pet.wantVisit = V_FRIEND; nowSend(N_YES, gotMac); play(S_FRIEND);
      } else nowSend(N_NO, gotMac);
    } else if (asking.until && !memcmp(gotMac, asking.mac, 6)) {
      asking.until = 0;
      if (kind == N_YES && calm()) { strlcpy(trip.peer, asking.name, 13); pet.wantVisit = V_TRIP; play(S_FRIEND); }
      else { snprintf(line, sizeof(line), "%s est occupé. Plus tard !", asking.name); pet.say(line, 2.6f); }
    }
    gotKind = N_IDLE;
  }
  if (asking.until && (int32_t)(now - asking.until) >= 0) { asking.until = 0; snprintf(line, sizeof(line), "%s ne répond pas. Plus tard !", asking.name); pet.say(line, 2.6f); }
  int near = nearCount();
  if (!near || !pet.has(I_CRATE)) { nextFriend = 0; return; }
  if (!nextFriend) nextFriend = (now + random(60000, 180000)) | 1;
  if ((int32_t)(now - nextFriend) >= 0 && calm()) {
    int pick = random(near);
    nextFriend = (now + random(2400000, 5400000)) | 1;
    for (const Peer &q : peers) if (alive(q) && pick-- == 0) { goVisit(q); break; }
  }
}

#define BLE_SERVICE "494c554e-0001-4c61-626f-000000000001"
#define BLE_WIFI "494c554e-0002-4c61-626f-000000000001"
#define BLE_STATE "494c554e-0003-4c61-626f-000000000001"
uint32_t blePass = 0;
bool bleUp = false;
volatile bool bleGot = false;
char bleSsid[33] = "", blePwd[64] = "";
NimBLECharacteristic *bleState = nullptr;
struct BleWifi : NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c) override {
    std::string v = c->getValue();
    size_t cut = v.find('\n');
    std::string ssid = v.substr(0, cut), pwd = cut == std::string::npos ? "" : v.substr(cut + 1);
    if (ssid.empty() || ssid.size() > 32 || pwd.size() > 63) return;
    strlcpy(bleSsid, ssid.c_str(), sizeof(bleSsid)); strlcpy(blePwd, pwd.c_str(), sizeof(blePwd));
    bleGot = true;
  }
} bleWifi;
void bleStart() {
  blePass = 100000 + esp_random() % 900000;
  NimBLEDevice::init("Ilun");
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityPasskey(blePass);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEService *svc = NimBLEDevice::createServer()->createService(BLE_SERVICE);
  svc->createCharacteristic(BLE_WIFI, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN)->setCallbacks(&bleWifi);
  bleState = svc->createCharacteristic(BLE_STATE, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  bleState->setValue("ready");
  svc->start();
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(BLE_SERVICE);
  adv->start();
  bleUp = true;
}
void bleStop() { NimBLEDevice::deinit(true); bleState = nullptr; bleUp = false; blePass = 0; }
void updateBle() {
  if (wifiState == WF_SETUP && !bleUp) bleStart();
  if (bleUp && bleGot) {
    bleGot = false;
    prefs.putString("ssid", bleSsid); prefs.putString("pass", blePwd);
    memset(blePwd, 0, sizeof(blePwd));
    bleState->setValue("received"); bleState->notify();
    wifiSaved = true; wifiT = millis();
  }
  if (wifiState != WF_SETUP && bleUp) bleStop();
}

const int PIN_LDR = 34;
const int LDR_DARK = 60, LDR_LIT = 20, DARK_LUM = 40;
float ldr = -1;
bool setAuto = true, roomDark = false;
void updateLdr(uint32_t now) {
  static uint32_t since = 0, last = 0;
  if (now - last < 1000) return;
  last = now;
  int v = analogRead(PIN_LDR);
  ldr = ldr < 0 ? v : ldr + (v - ldr) * 0.5f;
  bool wants = roomDark ? ldr > LDR_LIT : ldr > LDR_DARK;
  if (wants == roomDark) since = now; else if (now - since > 3000) { roomDark = wants; since = now; }
}

void labSetup() {
  setVol = min<int>(prefs.getUChar("vol", 1), 3); setGlow = prefs.getBool("glow", true); setAuto = prefs.getBool("auto", true);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  if (prefs.isKey("name")) prefs.getString("name", myName, sizeof(myName));
  if (prefs.isKey("friends")) prefs.getBytes("friends", friends, sizeof(friends));
  ledcSetup(CH_SOUND, 2000, 10); ledcAttachPin(PIN_SPEAKER, CH_SOUND); ledcWrite(CH_SOUND, 0);
  const int pins[3] = {PIN_LED_R, PIN_LED_G, PIN_LED_B}, chans[3] = {CH_R, CH_G, CH_B};
  for (int i = 0; i < 3; i++) { ledcSetup(chans[i], 19500, 8); ledcAttachPin(pins[i], chans[i]); }
  glow(0, 0, 0);
}
void labLoop(uint32_t now) {
  static Act was = A_COUNT;
  static Claude claudeWas = C_NONE;
  if (shown != was) { if (shown == A_PURR) play(S_PURR); else if (shown == A_HAPPY) play(S_HAPPY); was = shown; }
  if (pet.claude != claudeWas) {
    if (pet.claude == C_WAITING) play(S_ASK); else if (pet.claude == C_NONE && claudeWas == C_WORKING) play(S_DONE);
    claudeWas = pet.claude;
  }
  updateSound(now); updateGlow(now); updateButton(now); updateSd(now); updateFriends(now); updateBle(); updateLdr(now);
}
