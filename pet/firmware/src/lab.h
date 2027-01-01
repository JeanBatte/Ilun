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
const Note S_BELL[] = {{1319, 160}, {0, 40}, {1047, 260}, {0, 0}};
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
void updateSound(uint32_t now) { if (doorbell) { doorbell = false; play(S_BELL); } if (tune && (int32_t)(now - tuneT) >= 0) { tune++; note(); } }

void glow(int r, int g, int b) {
  static int was[3] = {-1, -1, -1};
  const int v[3] = {r, g, b}, ch[3] = {CH_R, CH_G, CH_B};
  for (int i = 0; i < 3; i++) if (v[i] != was[i]) { ledcWrite(ch[i], 255 - v[i]); was[i] = v[i]; }
}
void updateGlow(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 40) return;
  last = now;
  if (veilOn) { int v = 10 + lroundf(8 * sinf(now / 1600.0f)); glow(v, v / 2, v / 6); return; }
  if (!setGlow || screenOff || pet.s.lightsOff) { glow(0, 0, 0); return; }
  if (pet.claude == C_WORKING) { float k = 0.35f + 0.65f * (0.5f + 0.5f * sinf(now / 350.0f)); glow(30 * k, 10 * k, 70 * k); }
  else if (pet.claude == C_WAITING) { if ((now / 450) % 2) glow(0, 0, 0); else glow(56, 27, 0); }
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

struct Packet { char magic[4]; uint8_t kind, stage, room, memo; uint8_t to[6]; char name[12], figs[2][12]; uint32_t sheet; uint16_t pal[16]; int8_t gift; uint8_t round; uint16_t num; };
enum : uint8_t { N_HELLO, N_ASK, N_YES, N_NO, N_BACK, N_BYE, N_DUEL, N_TAP, N_IDLE = 255 };
struct Pal { char name[13], figs[2][13]; uint8_t room, memo, host, seen, told; };
Pal pals[3] = {};
uint8_t tripMac[6];
uint32_t palAt = 0;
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
  if (len != sizeof(Packet) || memcmp(data, "ILN4", 4)) return;
  const Packet *p = (const Packet *)data;
  if (p->kind == N_HELLO) {
    Peer *slot = &peers[0];
    for (Peer &q : peers) { if (!memcmp(q.mac, mac, 6)) { slot = &q; break; } if (q.seen < slot->seen) slot = &q; }
    memcpy(slot->mac, mac, 6); memcpy(slot->name, p->name, 12); slot->name[12] = 0; slot->seen = millis() | 1;
  } else if (!memcmp(p->to, myMac, 6) && gotKind == N_IDLE) { memcpy(&got, p, sizeof(got)); memcpy(gotMac, mac, 6); gotKind = p->kind; }
}
void nowSend(uint8_t kind, const uint8_t *to = EVERYONE) {
  Packet p = {};
  memcpy(p.magic, "ILN4", 4); p.kind = kind; p.stage = pet.stage(); p.room = pet.s.room; p.memo = trip.memo; p.sheet = sheetId(); p.gift = trip.gift; p.round = duel.n; p.num = duelNum;
  memcpy(p.to, to, 6); strncpy(p.name, myName, sizeof(p.name)); memcpy(p.pal, catPal, sizeof(p.pal));
  for (int i = 0; i < 2; i++) strncpy(p.figs[i], cfg.figs[i], 12);
  esp_now_send(EVERYONE, (const uint8_t *)&p, sizeof(p));
}
bool calm() { return pet.act != A_SLEEP && !pet.busy() && visit.kind == V_NONE && !pet.wantVisit && game.type == G_NONE && menu == M_NONE && !pet.s.lightsOff && couch == 0 && !wake; }
void remember(bool host) {
  Pal m = {};
  strlcpy(m.name, trip.peer, 13); memcpy(m.figs, trip.figs, sizeof(m.figs));
  m.room = host ? pet.s.room : trip.room; m.memo = trip.memo; m.host = host; m.seen = 1;
  Pal list[3] = {};
  int n = 1;
  for (const Pal &q : pals) { if (!q.name[0]) continue; if (!strcmp(q.name, m.name)) { m.memo |= q.memo; m.seen = min(q.seen + 1, 99); } else if (n < 3) list[n++] = q; }
  list[0] = m; memcpy(pals, list, sizeof(pals));
  prefs.putBytes("pals", pals, sizeof(pals));
  palAt = (millis() + 9000) | 1;
}
void fill(char *out, size_t size, const char *fmt, const Pal &m) {
  size_t n = 0;
  for (const char *c = fmt; *c && n + 1 < size; c++) {
    const char *in = *c == '#' ? m.name : *c == '@' ? m.figs[0] : *c == '&' ? m.figs[1] : nullptr;
    if (*c == '%') { n += snprintf(out + n, size - n, "%d", m.seen); continue; }
    if (!in) { out[n++] = *c; continue; }
    if (!lang && strchr("AEIOUYH", in[0]) && n >= 3 && out[n - 1] == ' ' && out[n - 2] == 'e' && (out[n - 3] == 'd' || out[n - 3] == 'u')) { out[n - 2] = '\''; n--; }
    n += strlcpy(out + n, in, size - n);
  }
  out[min(n, size - 1)] = 0;
}
void palSay() {
  static const char *const DECOR[7][2] = {
    {"Son canapé est très moelleux.", "Il y a un beau tapis, chez #."}, {"Ça sentait bon dans sa cuisine !", "Sa cuisine est toute jolie."},
    {"Il y a plein de jouets, là-bas !", "On était dans la chambre des jouets."}, {"Son jardin est plein de fleurs.", "On a regardé le ciel, dans son jardin."},
    {"Le grand lit était tout doux.", "Sa chambre est bien rangée."}, {"Sa cave est pleine de trésors.", "Il fait bien frais, dans sa cave."},
    {"De son toit, on voit tout !", "On a regardé loin, depuis son toit."}};
  static const char *const MINE[4] = {"", "On m'a fait des caresses, chez #.", "On a goûté ensemble, chez #.", "On a bien joué à la balle, chez #."};
  static const char *const THEIRS[4] = {"", "# adore les caresses.", "# a tout mangé, l'autre jour.", "# joue bien à la balle !"};
  static char line[64];
  const char *f[20];
  int n = 0, c = 0;
  for (const Pal &q : pals) n += q.name[0] != 0;
  if (!n) return;
  Pal &m = pals[pals[0].told ? random(n) : 0];
  const char *const *decor = DECOR[m.room < 7 ? m.room : 0];
  bool a = m.figs[0][0], b = m.figs[1][0];
  f[c++] = "Je pense à #."; f[c++] = "# est mon ami."; f[c++] = "Tu te souviens de # ?";
  if (m.host) { f[c++] = "# reviendra me voir ?"; f[c++] = "C'était bien, la visite de #."; f[c++] = "J'ai montré la maison à #."; }
  else { f[c++] = "On retournera voir # ?"; f[c++] = "C'était bien, chez #."; f[c++] = decor[0]; f[c++] = decor[1]; }
  for (int k = 1; k < 4; k++) if (m.memo & (1 << k)) f[c++] = (m.host ? THEIRS : MINE)[k];
  if (m.seen > 1) f[c++] = m.host ? "# est déjà venu % fois !" : "Déjà % voyages chez # !";
  if (a) { f[c++] = m.host ? "# m'a parlé de @." : "J'ai vu @, chez #."; f[c++] = "@, c'est la famille de #."; }
  if (a && b) f[c++] = m.host ? "# vit avec @ et &." : "Chez #, il y a @ et &.";
  if (b) f[c++] = m.host ? "Il paraît que & gâte bien #." : "& m'a dit bonjour, chez #.";
  fill(line, sizeof(line), tx(!m.told && !m.host ? decor[random(2)] : f[random(c)]), m);
  if (m.told < 250) m.told++;
  pet.say(line, 3.4f);
}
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
  snprintf(line, sizeof(line), tx("Je vais voir %s ?"), q.name); pet.say(line, 2);
  return true;
}
void tripsTap(int x, int y) {
  int i = (y - 50) / 22, row = 0;
  if (menuFootTap(x, y, false) || x < 36 || x > 284 || y < 50 || y >= 138) return;
  for (const Peer &q : peers) if (alive(q) && row++ == i) { menu = M_NONE; goVisit(q); return; }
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
  if (trip.sendBack) { trip.sendBack = false; if (nowUp) nowSend(N_BACK, tripMac); }
  if (trip.sendBye) { trip.sendBye = false; if (nowUp) nowSend(N_BYE, tripMac); }
  if (palAt && (int32_t)(now - palAt) >= 0 && calm()) { palAt = (now + random(1200000, 2400000)) | 1; palSay(); }
  if (trip.done) {
    bool known = false;
    for (const auto &f : friends) known |= !strcmp(f, trip.peer);
    if (!known) keepMemo(trip.done == 2 ? K_GUEST : K_TRIP, 0, trip.peer);
    befriend(trip.peer); remember(trip.done == 2);
    pet.s.moo = clampf(pet.s.moo + (trip.done == 1 ? 10 : 8));
    if (trip.done == 1) { pet.s.bond = clampf(pet.s.bond + 1); if (trips < 3) { trips++; pet.earn(10); } }
    else if (guests < 3) { guests++; pet.earn(5); }
    trip.done = 0;
  }
  if (!nowUp) return;
  if (now - lastHello > 15000) { lastHello = now; nowSend(N_HELLO); }
  if (gotKind != N_IDLE) {
    uint8_t kind = gotKind;
    bool from = !memcmp(gotMac, tripMac, 6);
    auto meet = [&]() {
      memcpy(tripMac, gotMac, 6); memcpy(trip.peer, got.name, 12); trip.peer[12] = 0;
      for (int i = 0; i < 2; i++) { memcpy(trip.figs[i], got.figs[i], 12); trip.figs[i][12] = 0; }
      trip.memo = trip.sp = 0; trip.gift = -2; duel.on = false; trip.called = trip.sendBack = trip.sendBye = false; play(S_FRIEND);
    };
    if (kind == N_ASK) {
      if (calm() && !gone) {
        meet();
        trip.stage = min<uint8_t>(got.stage, SPR_COUNT / SPR_STAGE - 1); trip.same = got.sheet == sheetId();
        memcpy(trip.pal, got.pal, sizeof(trip.pal)); trip.x = -90; trip.textT = 0; trip.leave = 3.4f + STAY;
        pet.wantVisit = V_FRIEND; nowSend(N_YES, gotMac);
      } else nowSend(N_NO, gotMac);
    } else if (kind == N_BACK) {
      if (from && visit.kind == V_FRIEND) trip.leave = min(trip.leave, max(visit.t + 0.05f, 6.5f));
    } else if (kind == N_BYE) {
      if (from && visit.kind == V_TRIP) { trip.memo = got.memo; trip.gift = got.gift; trip.back = min(trip.back, visit.t + 3.2f); }
    } else if (kind == N_DUEL) {
      if (from && visit.kind == V_TRIP && trip.away) duelRound(got.round, got.num / 1000.0f);
    } else if (kind == N_TAP) {
      if (from && duel.on && got.round == duel.n) duel.theirs = got.num;
    } else if (asking.until && !memcmp(gotMac, asking.mac, 6)) {
      asking.until = 0;
      if (kind == N_YES && calm()) { meet(); trip.room = got.room; trip.back = 6.6f + STAY; pet.wantVisit = V_TRIP; }
      else { snprintf(line, sizeof(line), tx("%s est occupé. Plus tard !"), asking.name); pet.say(line, 2.6f); }
    }
    gotKind = N_IDLE;
  }
  if (asking.until && (int32_t)(now - asking.until) >= 0) { asking.until = 0; snprintf(line, sizeof(line), tx("%s ne répond pas. Plus tard !"), asking.name); pet.say(line, 2.6f); }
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
#define BLE_CONF "494c554e-0004-4c61-626f-000000000001"
volatile bool bleSet = false;
char bleSsid[33] = "", blePwd[64] = "", bleConf[40] = "";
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
struct BleConf : NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c) override {
    std::string v = c->getValue();
    if (v.empty() || v.size() >= sizeof(bleConf) || bleSet) return;
    strlcpy(bleConf, v.c_str(), sizeof(bleConf));
    bleSet = true;
  }
} bleConfig;
void bleApply() {
  for (char *line = strtok(bleConf, "\n"); line; line = strtok(nullptr, "\n")) {
    if (!strncmp(line, "n=", 2) && line[2]) { strlcpy(myName, line + 2, sizeof(myName)); prefs.putString("name", myName); }
    else if (!strncmp(line, "l=", 2)) { lang = line[2] == '1'; prefs.putUChar("lang", lang); }
  }
  bleSet = false;
}
void bleStart() {
  blePass = 100000 + esp_random() % 900000;
  NimBLEDevice::init("Ilun");
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityPasskey(blePass);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEService *svc = NimBLEDevice::createServer()->createService(BLE_SERVICE);
  svc->createCharacteristic(BLE_WIFI, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN)->setCallbacks(&bleWifi);
  svc->createCharacteristic(BLE_CONF, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN)->setCallbacks(&bleConfig);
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
  if (bleSet) bleApply();
  if (bleUp && bleGot) {
    bleGot = false;
    netKeep(bleSsid, blePwd);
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
  if (prefs.getBytesLength("pals") == sizeof(pals)) { prefs.getBytes("pals", pals, sizeof(pals)); if (pals[0].name[0]) palAt = (millis() + random(1200000, 2400000)) | 1; }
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
