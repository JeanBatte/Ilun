#include <Arduino.h>
#include <DNSServer.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#ifdef ILUN_LAB
#include <HTTPClient.h>
#endif
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

#include "family_z.h"
#include "iansa_z.h"
#include "logo.h"
#include "akazias.h"
#include "objects.h"
#include "i18n.h"
#include "pet.h"
#include "sprites_z.h"

const int PIN_BACKLIGHT = 21, PIN_LED_R = 4, PIN_LED_G = 16, PIN_LED_B = 17;
const int T_IRQ = 36, T_MOSI = 32, T_MISO = 39, T_CLK = 25, T_CS = 33;
const int T_X0 = 200, T_X1 = 3700, T_Y0 = 240, T_Y1 = 3800;

const int W = 320, H = 240, BAND = 40, FLOOR = 204, BAR = 208, CELL = 3;
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3); }
const uint16_t INK = rgb(28, 26, 38), PAPER = rgb(239, 234, 255), EDGE = rgb(84, 76, 115), BTN = rgb(58, 52, 80),
               VIOLET = rgb(122, 69, 214), LILAC = rgb(168, 132, 239), MUTED = rgb(167, 159, 198),
               ORANGE = rgb(255, 122, 26), YELLOW = rgb(255, 224, 102), PINK = rgb(255, 143, 177),
               BLUE = rgb(127, 200, 232), RED = rgb(255, 77, 77), AMBER = rgb(255, 179, 71);
const Obj *const FOOD_OBJ[FOOD_COUNT + 1] = {&OBJ_FISH, &OBJ_CHILI, &OBJ_BROCCOLI, &OBJ_TEA};
const uint16_t GREEN = rgb(123, 224, 138);
const uint16_t WINGS[6][2] = {{0, 0}, {rgb(40, 190, 180), rgb(24, 130, 126)}, {rgb(224, 72, 96), rgb(160, 44, 70)},
                              {rgb(240, 180, 50), rgb(180, 120, 30)}, {rgb(72, 140, 240), rgb(44, 92, 180)}, {rgb(240, 120, 200), rgb(180, 76, 150)}};
uint16_t catPal[16];

struct Anim { uint8_t sheet, row, frames; uint16_t ms; };
const Anim ANIMS[A_COUNT] = {
    {0, 0, 6, 5500}, {0, 1, 8, 1060}, {0, 2, 8, 1060}, {0, 3, 4, 700}, {0, 4, 5, 840}, {0, 5, 8, 1300},
    {0, 6, 6, 2400}, {0, 7, 6, 820},  {0, 8, 6, 2000}, {1, 0, 4, 600}, {1, 1, 2, 2600}, {1, 2, 4, 800},
    {1, 6, 8, 1500}, {1, 3, 2, 3000}, {1, 4, 2, 700},  {1, 5, 3, 450}, {1, 2, 4, 500}, {0, 0, 6, 5500}};
const uint8_t ICONS[8][7] = {
    {0x30, 0x7A, 0xFC, 0xFC, 0x7A, 0x30, 0x00}, {0x18, 0x30, 0x78, 0x18, 0x30, 0x60, 0x00},
    {0x48, 0xFC, 0xFC, 0xFC, 0x78, 0x30, 0x00}, {0x10, 0x38, 0x38, 0x7C, 0x7C, 0x38, 0x00},
    {0x38, 0x38, 0xFE, 0xFE, 0xFE, 0x38, 0x38}, {0x18, 0x14, 0x10, 0x10, 0x70, 0xF0, 0x60},
    {0x02, 0x04, 0x08, 0x38, 0x78, 0xF0, 0xA0}, {0x10, 0x30, 0x74, 0x7C, 0xFC, 0x78, 0x30}};
const char *const BUTTONS[5] = {"Manger", "Jouer", "Soins", "Bravo", "Dodo"};

TFT_eSPI tft;
TFT_eSprite band(&tft);
SPIClass touchSpi(VSPI);
XPT2046_Touchscreen touch(T_CS, T_IRQ);
Preferences prefs;
bool gone = false;
#define FW_VERSION "0.4.4"
bool doorbell = false;
char goneId[36] = "";
Pet pet;

enum Menu : uint8_t { M_NONE, M_FOOD, M_GAMES, M_CARE, M_INFO, M_SHOP, M_WIFI, M_SET, M_ZOO, M_TRIPS, M_ALBUM } menu = M_NONE;
struct Fx { char kind; float x, y, t; } fx[8] = {};
struct { bool down = false; int x = 0, y = 0; } finger;
Act shown = A_COUNT;
float animMs = 0;
int yo = 0;
uint32_t lastFrame = 0, lastSave = 0, lastClaude = 0;

enum GameType : uint8_t { G_NONE, G_CATCH, G_CHASE, G_SIMON, G_BREATHE };
enum Phase : uint8_t { P_SHOW, P_INPUT, P_OK, P_OVER };
const char *const GAME_NAMES[5] = {"", "Attrape !", "Chasse", "Fais comme moi", "Respire"};
const char *const GAME_HINTS[5] = {"", "Glisse le doigt : il te suit", "Touche les papillons : il tire", "", "Suis la barre, tranquillement"};
const char *const MOVE_NAMES[4] = {"Gauche", "Droite", "Saut", "Feu"};
const Act MOVE_ANIMS[4] = {A_RUNL, A_RUNR, A_HAPPY, A_FIRE};
struct Game {
  GameType type = G_NONE;
  float t, dur, spawn, flash, cool, fireT, pt, gx, gy, k;
  int score;
  Act anim;
  const char *label;
  struct { float x, y, vy; bool bad, on; } items[10];
  struct { float x, y0, y, vx, ph; bool on; } moths[3];
  struct { float x, y, vx, vy; bool on; } shots[6];
  uint8_t seq[40], len, i, pos;
  int8_t cur;
  Phase phase;
} game;

void addFx(char kind, float x, float y, float t) {
  for (Fx &e : fx) if (e.t <= 0) { e = {kind, x, y, t}; return; }
}

void startGame(GameType type) {
  game = Game();
  game.type = type; game.score = 0; game.anim = A_COUNT; game.gx = 160; game.gy = 60; game.label = nullptr;
  game.t = game.dur = 20; game.k = 0; game.spawn = 0.4f; game.flash = game.cool = game.fireT = 0;
  for (auto &it : game.items) it.on = false;
  for (auto &m : game.moths) m.on = false;
  for (auto &b : game.shots) b.on = false;
  if (type == G_SIMON) {
    game.len = 2; game.seq[0] = random(4); game.seq[1] = random(4);
    game.phase = P_SHOW; game.i = 0; game.cur = -1; game.pt = 0.8f; game.anim = A_IDLE; game.label = "Regarde bien…";
  }
  if (type == G_BREATHE) { game.t = game.dur = 50; game.anim = A_PURR; game.label = "Inspire…"; }
  pet.bubble[0] = 0;
}

void recenter(float dt) { pet.x += (0 - pet.x) * min(1.0f, dt * 6); }

void updateGame(float dt) {
  Game &G = game;
  if (G.type == G_CATCH) {
    G.t -= dt; G.anim = A_COUNT;
    if (finger.down) {
      float d = constrain(finger.x - 160, -92, 92) - pet.x, step = 340 * dt;
      if (fabsf(d) > 4) G.anim = d > 0 ? A_RUNR : A_RUNL;
      pet.x += fabsf(d) < step ? d : (d > 0 ? step : -step);
    }
    if ((G.spawn -= dt) <= 0) {
      G.spawn = max(0.35f, 0.9f - (20 - G.t) * 0.025f);
      for (auto &it : G.items) if (!it.on) { it = {rnd(52, 268), 26, rnd(70, 110) + (20 - G.t) * 3, rnd() < 0.25f, true}; break; }
    }
    float cx = 160 + pet.x, best = -1;
    for (auto &it : G.items) {
      if (!it.on) continue;
      it.y += it.vy * dt;
      if (it.y > 92 && it.y < 128 && fabsf(it.x - cx) < 44) {
        it.on = false;
        if (it.bad) { G.score = max(0, G.score - 1); G.flash = 0.5f; }
        else { G.score++; addFx('h', it.x, 90, 1); }
      } else if (it.y >= FLOOR - 4) it.on = false;
      else if (it.y > best) { best = it.y; G.gx = it.x; G.gy = it.y; }
    }
    if (G.flash > 0) { G.flash -= dt; G.anim = A_FAIL; }
  } else if (G.type == G_CHASE) {
    G.t -= dt; recenter(dt);
    if ((G.spawn -= dt) <= 0) {
      for (auto &m : G.moths) if (!m.on) {
        bool left = rnd() < 0.5f;
        G.spawn = rnd(0.6f, 1.3f);
        m = {left ? -10.0f : 330.0f, rnd(44, 120), 80, (left ? 1 : -1) * rnd(40, 90), rnd(0, 6), true};
        break;
      }
    }
    for (auto &m : G.moths) if (m.on) {
      m.x += m.vx * dt; m.ph += dt * 5; m.y = m.y0 + sinf(m.ph) * 8;
      if (m.x < -20 || m.x > 340) m.on = false;
    }
    for (auto &b : G.shots) if (b.on) {
      b.x += b.vx * dt; b.y += b.vy * dt;
      if (b.x < -10 || b.x > 330 || b.y < 10 || b.y > FLOOR) b.on = false;
      for (auto &m : G.moths) if (b.on && m.on && hypotf(m.x - b.x, m.y - b.y) < 15) { m.on = b.on = false; G.score++; addFx('h', m.x, m.y + 20, 1); }
    }
    G.cool -= dt; G.fireT -= dt;
    G.anim = G.fireT > 0 ? A_FIRE : A_COUNT;
  } else if (G.type == G_SIMON) {
    recenter(dt);
    G.pt -= dt;
    if (G.phase == P_SHOW) {
      if (G.pt <= 0) {
        if (G.i >= G.len) { G.phase = P_INPUT; G.pos = 0; G.cur = -1; G.label = "À toi !"; }
        else { G.cur = G.seq[G.i++]; G.pt = 0.85f; }
      }
      G.anim = G.cur >= 0 && G.pt > 0.2f ? MOVE_ANIMS[G.cur] : A_IDLE;
    } else if (G.phase == P_INPUT) { if (G.pt <= 0) G.anim = A_IDLE; }
    else if (G.phase == P_OK) {
      if (G.pt <= 0) {
        if (G.len < sizeof(G.seq)) G.seq[G.len++] = random(4);
        G.phase = P_SHOW; G.i = 0; G.cur = -1; G.pt = 0.5f; G.label = "Regarde bien…";
      }
    } else if (G.pt <= 0) G.t = 0;
  } else if (G.type == G_BREATHE) {
    G.t -= dt; recenter(dt);
    float ph = fmodf(50 - G.t, 10);
    G.k = ph < 4 ? ph / 4 : 1 - (ph - 4) / 6;
    G.label = ph < 4 ? "Inspire…" : "Expire…";
  }
  if (G.t <= 0) {
    int result = G.type == G_SIMON ? G.score * 2 : (G.score + 1) / 2;
    bool calm = G.type == G_BREATHE;
    G.type = G_NONE;
    pet.x = constrain(pet.x, -56.0f, 56.0f);
    if (calm) pet.breathed(); else pet.played(result);
  }
}

int catCell = 3;
int scaleY(int y) { return FLOOR - (FLOOR - y) * catCell / 3; }
int mouthY() { Stage st = pet.stage(); return scaleY(136 + (st == S_BABY ? 16 : st == S_YOUNG ? 6 : 0)); }

void tapGame(int x, int y) {
  Game &G = game;
  if (G.type == G_CHASE && G.cool <= 0 && y < BAR) {
    float mx = 160 + pet.x, my = mouthY(), d = max(1.0f, hypotf(x - mx, y - my));
    G.cool = 0.35f; G.fireT = 0.3f; G.gx = x; G.gy = y;
    for (auto &b : G.shots) if (!b.on) { b = {mx, my, (x - mx) / d * 260, (y - my) / d * 260, true}; break; }
  } else if (G.type == G_SIMON && G.phase == P_INPUT && y >= BAR) {
    int k = constrain(x / 80, 0, 3);
    G.anim = MOVE_ANIMS[k]; G.pt = 0.5f;
    if (k != G.seq[G.pos]) { G.phase = P_OVER; G.anim = A_LOOK; G.pt = 1.3f; G.label = "Presque !"; }
    else if (++G.pos >= G.len) { G.score++; G.phase = P_OK; G.pt = 0.9f; G.label = "Bravo !"; }
  }
}

float couch = 0, wakeT = 0;
uint8_t wake = 0;

enum { MARINE, ONDINE };
struct Actor { bool on; float x; uint8_t pose; bool flip; const char *text; float textT; } actors[2] = {};
struct { Visit kind = V_NONE; float t = 0, prev = 0, spot = 160, broom = 0; bool pyjama = false, sweeping = false; uint8_t who = 0; } visit;
int8_t cleanWho = -1;
const float LEFT = 56, RIGHT = 264, OUT_L = -60, OUT_R = 380;

struct { bool on; float x; Act act; const char *text; float textT; } ian = {};
struct { bool on, box, hide, away, same, called, sendBack, sendBye; float x, crate, textT, back, leave, spT0, spD; Act act; const char *text;
         uint8_t stage, done, sp, memo, room; int8_t gift; char peer[13], figs[2][13], line[52]; uint16_t pal[16]; } trip = {};
enum : uint8_t { T_PET = 1, T_SNACK, T_PLAY, T_GIFT, T_DUEL };
float sunUp = 8, sunDown = 17;
enum : uint8_t { K_EMPTY, K_SNOW, K_FEAST, K_BDAY, K_MINE, K_ROOM, K_ITEM, K_TREASURE, K_PAGES, K_GREW, K_TRIP, K_GUEST, K_GIFT, K_DUEL };
#ifdef ILUN_LAB
enum : int8_t { WX_NONE = -1, WX_CLEAR, WX_CLOUD, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM };
const uint8_t ALBUM_N = 32;
struct Cfg { char city[24]; float lat, lon; uint8_t located, veil, born[3]; char figs[2][13]; struct { char name[13]; uint8_t d, m; } dates[6]; } cfg = {};
struct Memo { uint8_t kind, arg, d, m, y; char name[13]; } album[ALBUM_N] = {};
struct Duel { bool on, host; uint8_t n, me, them; int8_t won; float wait, t, show, early, idle; int32_t mine, theirs; } duel = {};
uint16_t duelNum = 0;
bool veilOn = false;
void keepMemo(uint8_t kind, uint8_t arg = 0, const char *name = "");
const char *takeGift();
void duelRound(uint8_t n, float wait);
bool together(uint8_t k, float d);
uint16_t wxTint(uint16_t c);
#else
inline void keepMemo(uint8_t, uint8_t = 0, const char * = "") {}
inline uint16_t wxTint(uint16_t c) { return c; }
#endif
const float STAY = 180;
bool isTrip() { return visit.kind == V_TRIP || visit.kind == V_FRIEND; }
bool guestReady() { return visit.kind == V_FRIEND && trip.on && visit.t >= 6.4f && visit.t < trip.leave - 0.5f; }
float bolt = 0, boltX = 160;
const Anim &ianAnim(Act a, int &row) {
  switch (a) {
    case A_RUNR: row = 1; break;
    case A_RUNL: row = 2; break;
    case A_ATTENTION: row = 3; break;
    case A_HAPPY: row = 4; break;
    case A_LOOK: row = 5; break;
    case A_SLEEP: row = 6; break;
    case A_PURR: row = 7; break;
    case A_GROOM: row = 8; break;
    default: a = A_IDLE; row = 0;
  }
  return ANIMS[a];
}
void ianDo(Act a) { ian.act = a; }
void ianSay(const char *text, float d = 3) { ian.text = text; ian.textT = d; }
bool ianWalk(float x0, float x1, float t0, float t1) {
  if (visit.t < t0) return false;
  ian.on = true;
  if (visit.t >= t1) { ian.x = x1; return false; }
  ian.x = x0 + (x1 - x0) * (visit.t - t0) / (t1 - t0); ian.act = x1 < x0 ? A_RUNL : A_RUNR;
  return true;
}
void strike(float x) { bolt = 0.22f; boltX = x; }

bool at(float T) { return visit.prev < T && visit.t >= T; }
void pose(int who, uint8_t p, bool flip = false) { actors[who].pose = p; actors[who].flip = flip; }
void speak(int who, const char *text, float d = 3.2f) { actors[who].text = text; actors[who].textT = d; }
bool walk(int who, float x0, float x1, float t0, float t1) {
  Actor &a = actors[who];
  if (visit.t < t0) return false;
  a.on = true;
  if (visit.t >= t1) { a.x = x1; return false; }
  a.x = x0 + (x1 - x0) * (visit.t - t0) / (t1 - t0); a.flip = x1 < x0;
  a.pose = (int)(visit.t * 6) % 2 ? P_WALK_A : P_WALK_B;
  return true;
}
uint8_t stand() { return fmodf(visit.t, 3.7f) < 0.18f ? P_BLINK : P_STAND; }
uint8_t laugh() { return (int)(visit.t * 5) % 2 ? O_LAUGH_A : O_LAUGH_B; }
uint8_t dance() { static const uint8_t D[4] = {O_DANCE_A, O_DANCE_C, O_DANCE_B, O_DANCE_C}; return D[(int)(visit.t * 3) % 4]; }
uint8_t sway() { return (int)(visit.t * 1.5f) % 2 ? M_SWAY_A : M_SWAY_B; }
uint8_t reading() { return fmodf(visit.t, 4.5f) < 0.6f ? M_READ_B : M_READ_A; }
void catDo(Act a) { pet.hold = true; pet.holdAct = a; if (!pet.busy() && pet.act != A_SLEEP) pet.phase(a, 1.5f); }

void endVisit() {
  visit.kind = V_NONE; visit.pyjama = false; visit.sweeping = false; pet.hold = false;
  for (Actor &a : actors) a = Actor();
  ian = {};
  trip.on = trip.box = trip.hide = trip.away = false;
  pet.absent = false;
}

void updateVisit(float dt) {
  if (!visit.kind) {
    if (!pet.wantVisit) return;
    if (pet.act == A_SLEEP || pet.busy() || couch > 0 || wake) { if (pet.wantVisit != V_CLEAN) pet.visT = min(pet.visT, 90.0f); pet.wantVisit = V_NONE; return; }
    visit.kind = pet.wantVisit; visit.t = visit.prev = 0; pet.wantVisit = V_NONE; menu = M_NONE;
    doorbell = visit.kind < V_CLEAN || (visit.kind > V_CLEAN && visit.kind < V_TRIP);
    if (visit.kind == V_CLEAN) {
      const Mark *spot = nullptr;
      for (const Mark &m : pet.marks) if (m.t > 0) spot = &m;
      if (!spot) { visit.kind = V_NONE; return; }
      visit.spot = 115 + spot->x; visit.who = cleanWho < 0 ? random(2) : cleanWho; cleanWho = -1;
    }
    catDo(A_LOOK);
  }
  visit.prev = visit.t; visit.t += dt;
  const float t = visit.t;
  float end = 10;
  bool center = true;
  float home = 0;
  for (Actor &a : actors) if (a.textT > 0) a.textT -= dt;
  if (ian.textT > 0) ian.textT -= dt;
  if (bolt > 0) bolt -= dt;
  switch (visit.kind) {
    case V_HELLO:
      end = 9;
      if (walk(ONDINE, OUT_L, LEFT + 14, 0, 1.6f)) {}
      else if (t < 4) pose(ONDINE, P_WAVE);
      else if (t < 6.5f) pose(ONDINE, laugh());
      else walk(ONDINE, LEFT + 14, OUT_L, 6.5f, 8.5f);
      if (at(1.6f)) { speak(ONDINE, PICK("Coucou Ilun !", "Iluuun ! C'est moi !", "Bonjour mon chat !")); catDo(A_ATTENTION); }
      if (at(4)) { speak(ONDINE, "Hi hi hi !", 2); catDo(A_HAPPY); }
      break;
    case V_MPET:
      end = 12.5f;
      if (walk(MARINE, OUT_R, RIGHT - 46, 0, 2.2f)) {}
      else if (t < 8.5f) pose(MARINE, M_PET, true);
      else if (t < 10) pose(MARINE, P_WAVE, true);
      else walk(MARINE, RIGHT - 46, OUT_R, 10, 12.2f);
      if (at(2.2f)) { speak(MARINE, PICK("Bonjour mon chat.", "Viens là, toi.", "Mon beau dragon.")); catDo(A_PURR); pet.s.bond = clampf(pet.s.bond + 0.5f); }
      if (at(5.8f)) speak(MARINE, PICK("Tu es le plus beau.", "Doux comme un nuage.", "Tu veilles bien sur lui ?"));
      if (at(8.5f)) catDo(A_ATTENTION);
      break;
    case V_PLAY: {
      end = 13.5f; center = t < 1.5f || t > 9;
      if (walk(ONDINE, OUT_L, LEFT, 0, 1.5f)) {}
      else if (t < 9) {
        float ph = (t - 1.5f) * 1.5f;
        pet.x = 56 * sinf(ph);
        Act run = cosf(ph) > 0 ? A_RUNR : A_RUNL;
        if (pet.act != run && pet.act != A_SLEEP) pet.phase(run, 1); pet.holdAct = run;
        actors[ONDINE].x = 160 + 118 * sinf(ph - 1.1f); actors[ONDINE].flip = cosf(ph - 1.1f) < 0;
        actors[ONDINE].pose = (int)(t * 7) % 2 ? P_WALK_A : P_WALK_B;
      } else if (t < 11.3f) pose(ONDINE, laugh());
      else walk(ONDINE, actors[ONDINE].x, OUT_L, 11.3f, 13.2f);
      if (at(1.5f)) speak(ONDINE, PICK("Attrape-moi !", "Je vais t'attraper !", "Cours, Ilun, cours !"));
      if (at(9)) { catDo(A_HAPPY); speak(ONDINE, PICK("Encore ! Encore !", "T'es trop rapide !")); }
      break;
    }
    case V_DANCE:
      end = 14;
      if (walk(ONDINE, OUT_L, LEFT + 10, 0, 1.5f)) {}
      else if (t < 10) pose(ONDINE, dance(), (int)(t * 0.75f) % 2);
      else if (t < 11.6f) pose(ONDINE, P_CHEER);
      else walk(ONDINE, LEFT + 10, OUT_L, 11.6f, 13.6f);
      if (at(1.5f)) { speak(ONDINE, PICK("Regarde, je danse !", "On danse, Ilun ?")); pet.show(EV_NOTES, 8.5f); }
      if (at(3)) catDo(A_HAPPY);
      if (at(10)) { speak(ONDINE, "Tadaaa !", 2); catDo(A_ATTENTION); }
      break;
    case V_READ:
      end = 30;
      if (walk(MARINE, OUT_L, LEFT + 6, 0, 2.2f)) {}
      else if (t < 26) pose(MARINE, reading());
      else walk(MARINE, LEFT + 6, OUT_L, 26.5f, 29);
      if (at(2.2f)) { speak(MARINE, PICK("Un petit chapitre…", "Je lis un peu près de toi.")); catDo(A_LOOK); }
      if (at(9)) catDo(A_PURR);
      if (at(15)) speak(MARINE, PICK("Écoute ça, Ilun…", "Mmh, joli passage.", "Tu aimerais cette histoire."));
      if (at(26)) { pose(MARINE, P_WAVE); catDo(A_ATTENTION); }
      break;
    case V_STORY: {
      end = 33;
      if (walk(MARINE, OUT_L, LEFT, 0, 2.2f)) {}
      else if (t < 27) pose(MARINE, reading());
      else walk(MARINE, LEFT, OUT_L, 28, 30.5f);
      if (walk(ONDINE, OUT_R, RIGHT - 8, 0.6f, 2.6f)) {}
      else if (t >= 2.6f && t < 21) pose(ONDINE, t > 15 && t < 17.5f ? laugh() : stand(), true);
      else if (t >= 21 && t < 28) pose(ONDINE, t < 23.5f ? P_CHEER : stand(), true);
      else walk(ONDINE, RIGHT - 8, OUT_R, 28, 30);
      static const char *const TALES[3][4] = {
          {"Il était une fois…", "…un petit dragon noir…", "…qui gardait un bureau.", "Et il fut très aimé. Fin."},
          {"Il était une fois…", "…une chatte grise…", "…qui commandait au vent.", "Et la tempête ronronna. Fin."},
          {"Il était une fois…", "…une petite fille…", "…qui dansait avec les chats.", "Et tout le monde rit. Fin."}};
      static uint8_t tale = 0;
      if (at(0.1f)) tale = random(3);
      for (int k = 0; k < 4; k++) if (at(3 + k * 5.5f)) speak(MARINE, TALES[tale][k], 4.5f);
      if (at(3)) catDo(A_LOOK);
      if (at(12)) catDo(A_PURR);
      if (at(23.5f)) { speak(ONDINE, PICK("Encore une !", "Encore, maman !")); catDo(A_HAPPY); }
      break;
    }
    case V_JAZZ:
      end = 30;
      if (walk(MARINE, OUT_L, LEFT + 6, 0, 2.2f)) {}
      else if (t < 24) pose(MARINE, sway());
      else if (t < 26) pose(MARINE, P_WAVE);
      else walk(MARINE, LEFT + 6, OUT_L, 26, 28.5f);
      if (walk(ONDINE, OUT_R, RIGHT - 6, 11, 12.6f)) {}
      else if (t >= 12.6f && t < 24) pose(ONDINE, dance(), true);
      else if (t >= 24 && t < 26) pose(ONDINE, P_WAVE, true);
      else walk(ONDINE, RIGHT - 6, OUT_R, 26, 28);
      if (at(2.2f)) { speak(MARINE, PICK("Un peu de jazz ?", "Écoute ce saxophone…")); pet.show(EV_NOTES, 21.5f); }
      if (at(4.5f)) catDo(A_PURR);
      if (at(13)) { speak(ONDINE, "Moi aussi je danse !"); catDo(A_HAPPY); }
      if (at(18)) catDo(A_PURR);
      break;
    case V_CUDDLE:
      end = 16;
      if (walk(MARINE, OUT_L, LEFT + 46, 0, 2.2f)) {} else if (t < 11.5f) pose(MARINE, M_PET); else walk(MARINE, LEFT + 46, OUT_L, 12, 14.5f);
      if (walk(ONDINE, OUT_R, RIGHT - 48, 0.4f, 2.2f)) {} else if (t >= 2.2f && t < 11.5f) pose(ONDINE, O_PET, true); else walk(ONDINE, RIGHT - 48, OUT_R, 12, 14);
      if (at(2.3f)) { catDo(A_PURR); speak(ONDINE, "Câlin !", 2.4f); pet.show(EV_HEARTS, 8); pet.s.bond = clampf(pet.s.bond + 1); pet.s.moo = clampf(pet.s.moo + 8); }
      if (at(5.5f)) speak(MARINE, PICK("Notre Ilun.", "Il ronronne fort !"));
      break;
    case V_DOLL:
      end = 14.5f;
      if (walk(ONDINE, OUT_L, LEFT + 30, 0, 1.8f)) {}
      else if (t < 9) pose(ONDINE, O_DOLL);
      else if (t < 11.5f) pose(ONDINE, laugh());
      else walk(ONDINE, LEFT + 30, OUT_L, 11.5f, 13.8f);
      if (at(1.8f)) { speak(ONDINE, "Ilun, voici mon bébé."); catDo(A_LOOK); }
      if (at(5.2f)) { speak(ONDINE, "Fais-lui un bisou !"); catDo(A_ATTENTION); }
      if (at(9)) catDo(A_HAPPY);
      break;
    case V_COURAGE:
      end = 12;
      if (walk(ONDINE, OUT_R, RIGHT - 20, 0, 1.7f)) {}
      else if (t < 5) pose(ONDINE, P_WAVE, true);
      else if (t < 8.5f) pose(ONDINE, P_CHEER, true);
      else walk(ONDINE, RIGHT - 20, OUT_R, 9, 11);
      if (at(1.7f)) { speak(ONDINE, PICK("Bon courage papa !", "Coucou papa !", "Tu rentres bientôt ?")); catDo(A_ATTENTION); }
      if (at(5)) { speak(ONDINE, PICK("Je t'aime grand comme ça !", "Bisous bisous !")); catDo(A_HAPPY); pet.show(EV_HEARTS, 4); }
      break;
    case V_LEAVES:
      end = 23;
      if (walk(ONDINE, OUT_L, LEFT + 20, 0, 1.8f)) {}
      else if (t < 16) pose(ONDINE, (int)(t * 1.2f) % 3 ? (uint8_t)O_LEAVES : (uint8_t)P_CHEER);
      else if (t < 19) pose(ONDINE, laugh());
      else walk(ONDINE, LEFT + 20, OUT_L, 19.5f, 22);
      if (walk(MARINE, OUT_R, RIGHT - 6, 11, 13.2f)) {}
      else if (t >= 13.2f && t < 19) pose(MARINE, t < 16 ? P_CHEER : stand(), true);
      else walk(MARINE, RIGHT - 6, OUT_R, 19.5f, 22);
      if (at(1.8f)) { speak(ONDINE, "Des feuilles !!"); pet.show(EV_LEAVES, 17); }
      if (at(4)) catDo(A_HAPPY);
      if (at(8.5f)) speak(ONDINE, "J'en ai plein la tête !");
      if (at(13.5f)) speak(MARINE, PICK("Quelle belle pagaille !", "C'est l'automne chez Ilun !"));
      if (at(16)) catDo(A_PURR);
      break;
    case V_BALLET:
      end = 27; visit.pyjama = true;
      if (walk(ONDINE, OUT_L, LEFT + 16, 0, 1.8f)) {}
      else if (t < 5) pose(ONDINE, P_WAVE);
      else if (t < 19) pose(ONDINE, dance(), (int)(t * 0.75f) % 2);
      else if (t < 23) pose(ONDINE, P_CHEER);
      else walk(ONDINE, LEFT + 16, OUT_L, 23, 25.5f);
      if (walk(MARINE, OUT_R, RIGHT - 4, 2.5f, 4.6f)) {}
      else if (t >= 4.6f && t < 23) pose(MARINE, t > 19 ? P_CHEER : stand(), true);
      else walk(MARINE, RIGHT - 4, OUT_R, 23, 25.5f);
      if (at(1.9f)) { speak(ONDINE, "Mesdames et messieurs…"); catDo(A_LOOK); }
      if (at(5)) { speak(ONDINE, "Le grand spectacle !"); pet.show(EV_NOTES, 14); }
      if (at(9)) catDo(A_HAPPY);
      if (at(14)) catDo(A_PURR);
      if (at(19)) { pet.show(EV_CONFETTI, 6); speak(MARINE, "Bravo ma puce !"); catDo(A_HAPPY); }
      break;
    case V_FAMILY:
      end = 20;
      if (walk(MARINE, OUT_L, LEFT + 8, 0, 2.2f)) {} else if (t < 10) pose(MARINE, P_WAVE); else if (t < 15) pose(MARINE, P_CHEER); else walk(MARINE, LEFT + 8, OUT_L, 15.5f, 18);
      if (walk(ONDINE, OUT_R, RIGHT - 10, 0.3f, 2.2f)) {} else if (t >= 2.2f && t < 10) pose(ONDINE, P_WAVE, true); else if (t >= 10 && t < 15) pose(ONDINE, P_CHEER, true); else walk(ONDINE, RIGHT - 10, OUT_R, 15.5f, 17.8f);
      if (at(2.4f)) { speak(MARINE, "On pense à toi.", 4); catDo(A_PURR); pet.show(EV_HEARTS, 12); pet.s.moo = clampf(pet.s.moo + 12); }
      if (at(6)) speak(ONDINE, "Bisous papa !", 3.5f);
      home = -40;
      if (ianWalk(OUT_R, 226, 1, 2.6f)) {} else if (t >= 15.5f) ianWalk(226, OUT_R, 15.5f, 17.6f);
      if (at(2.6f)) ianDo(A_PURR);
      if (at(10)) { pet.show(EV_CONFETTI, 5); catDo(A_HAPPY); ianDo(A_HAPPY); }
      break;
    case V_CLEAN: {
      end = 12;
      int w = visit.who;
      bool fromL = visit.spot < 190;
      float out = fromL ? OUT_L : OUT_R, stop = visit.spot + (fromL ? -40 : 40);
      if (walk(w, out, stop, 0, 2)) {}
      else if (t < 7.5f) { pose(w, w ? (uint8_t)O_PET : (uint8_t)M_PET, !fromL); actors[w].x = stop + sinf(t * 9) * 4; visit.sweeping = w == MARINE; visit.broom = visit.spot + sinf(t * 9) * 9; }
      else if (t < 9.5f) pose(w, P_WAVE, !fromL);
      else walk(w, stop, out, 9.5f, 11.7f);
      if (at(2)) { speak(w, w ? PICK("Oh oh ! Je nettoie !", "Ilun a fait des bêtises !") : PICK("Ilun… encore tes flammes !", "Allez, un coup de balai.")); catDo(A_LOOK); }
      if (at(7.5f)) {
        for (Mark &m : pet.marks) m.t = 0;
        visit.sweeping = false;
        speak(w, w ? PICK("Coquin d'Ilun !", "Tout propre !") : PICK("Voilà, tout propre.", "Petit dragon, va."));
        catDo(A_ATTENTION);
      }
      break;
    }
    case V_TRIP: {
      const float park = 236, back = trip.back;
      end = back + 3.3f; home = 0;
      trip.hide = t >= 1.7f && t < back + 1.4f;
      pet.absent = trip.hide;
      trip.away = t >= 3.2f && t < back;
      trip.box = !trip.away;
      if (t < 1) trip.crate = 380 + (park - 380) * t;
      else if (t < 1.9f) trip.crate = park;
      else if (t < 3.2f) trip.crate = park + (380 - park) * (t - 1.9f) / 1.3f;
      else if (t < back + 1) trip.crate = 380 + (park - 380) * (t - back);
      else if (t < back + 1.9f) trip.crate = park;
      else trip.crate = park + (380 - park) * min(1.0f, (t - back - 1.9f) / 1.3f);
      if (at(0.2f)) { catDo(A_HAPPY); snprintf(trip.line, sizeof(trip.line), tx("En route chez %s !"), trip.peer); pet.say(trip.line, 1.5f); }
      if (at(back + 1.4f)) catDo(A_HAPPY);
      if (at(back + 3.2f)) {
        trip.done = 1;
        const char *present = nullptr;
#ifdef ILUN_LAB
        present = takeGift();
#endif
        if (present) pet.say(present, 3.4f);
        else if (trip.memo & (1 << T_DUEL)) pet.say("On a fait la course à la souris !", 2.8f);
        else if (trip.memo & (1 << T_PLAY)) { pet.earn(3); pet.say("On a joué à la balle !", 2.8f); }
        else if (trip.memo & (1 << T_SNACK)) pet.say("J'ai bien mangé là-bas !", 2.8f);
        else if (trip.memo & (1 << T_PET)) pet.say("On m'a fait des caresses !", 2.8f);
        else { snprintf(trip.line, sizeof(trip.line), tx("Je reviens de chez %s !"), trip.peer); pet.say(trip.line, 2.8f); }
      }
      break;
    }
    case V_FRIEND: {
      static const Act GUEST[5] = {A_LOOK, A_PURR, A_HAPPY, A_GROOM, A_ATTENTION}, HOST[5] = {A_HAPPY, A_LOOK, A_PURR, A_HAPPY, A_LOOK};
      const float park = 30, leave = trip.leave;
      const bool sp = trip.sp && t < trip.spT0 + trip.spD;
      end = leave + 3.3f; home = 44;
      trip.box = t >= 3.4f;
      trip.crate = t < 4.4f ? -40 + (park + 40) * (t - 3.4f) : t < leave + 2 ? park : park + (-60 - park) * min(1.0f, (t - leave - 2) / 1.2f);
      trip.on = t >= 5 && t < leave + 1.6f;
      if (trip.textT > 0) trip.textT -= dt;
      if (t < 5) {}
      else if (t < 6.4f) { trip.x = park + (104 - park) * (t - 5) / 1.4f; trip.act = A_RUNR; }
      else if (t >= leave) { trip.x = 104 + (park - 104) * min(1.0f, (t - leave) / 1.4f); trip.act = A_RUNL; }
      else if (sp) {
        bool beat = (int)((t - trip.spT0) * 1.2f) % 2;
        Act mine = trip.sp == T_SNACK ? A_EAT : trip.sp == T_PLAY ? (beat ? A_ATTENTION : A_HAPPY) : pet.holdAct;
        trip.act = trip.sp == T_SNACK ? A_EAT : trip.sp == T_PLAY ? (beat ? A_HAPPY : A_ATTENTION) : A_PURR;
        if (pet.holdAct != mine) catDo(mine);
      }
      else if (t < 9) trip.act = A_HAPPY;
      else if (t < leave) {
        int k = (int)((t - 9) / 5);
        trip.act = GUEST[k % 5];
        if (visit.prev < 9 || (int)((visit.prev - 9) / 5) != k) catDo(HOST[k % 5]);
      }
      if (at(5)) { catDo(A_ATTENTION); snprintf(trip.line, sizeof(trip.line), tx("Oh ! %s !"), trip.peer); pet.say(trip.line, 2.4f); }
      if (at(7)) { trip.text = PICK("Coucou !", "Je passais par là !", "Salut, toi !"); trip.textT = 2.6f; catDo(A_HAPPY); }
      if (at(20)) { trip.text = PICK("C'est joli chez toi.", "On est bien, ici.", "Tu as de la chance !"); trip.textT = 2.8f; }
      if (at(leave - 1.5f)) { trip.text = PICK("À bientôt !", "Je rentre. Merci !", "Viens me voir aussi !"); trip.textT = 2.6f; catDo(A_ATTENTION); }
      if (at(leave)) trip.sendBye = true;
      if (at(leave + 3)) { trip.done = 2; pet.say(PICK("J'adore avoir de la visite.", "Quelle belle visite !"), 2.4f); }
      break;
    }
    case V_IPASS:
      end = 12; home = -56;
      if (ianWalk(OUT_R, 236, 0, 2)) {} else if (t >= 9) ianWalk(236, OUT_R, 9, 11.5f);
      if (at(2)) { ianDo(A_ATTENTION); ianSay(PICK("Mrrp.", "Salut, grand frère.", "C'est moi !")); catDo(A_ATTENTION); }
      if (at(4.5f)) { ianDo(A_PURR); catDo(A_PURR); }
      if (at(7.5f)) { ianDo(A_HAPPY); catDo(A_HAPPY); }
      break;
    case V_INAP:
      end = 52; home = 56;
      if (ianWalk(OUT_L, 84, 0, 2.2f)) {} else if (t >= 47) ianWalk(84, OUT_L, 48, 50.5f);
      if (at(2.2f)) { ianDo(A_GROOM); ianSay(PICK("Pousse-toi un peu.", "Je m'installe.")); catDo(A_LOOK); }
      if (at(6)) { ianDo(A_SLEEP); catDo(A_PURR); }
      if (at(44)) { ianDo(A_ATTENTION); ianSay("Mmh… bien dormi.", 2.5f); catDo(A_HAPPY); }
      if (t > 6 && t < 44 && random(100) < 3) addFx('z', ian.x + 30, 150, 2.5f);
      break;
    case V_ICHASE: {
      end = 14; center = t < 1.8f || t > 9.5f; home = t < 1.8f ? 40 : -56;
      if (ianWalk(OUT_L, 60, 0, 1.8f)) {}
      else if (t < 9.5f) {
        float ph = (t - 1.8f) * 1.7f;
        pet.x = 70 * sinf(ph);
        Act run = cosf(ph) > 0 ? A_RUNR : A_RUNL;
        if (pet.act != run && pet.act != A_SLEEP) pet.phase(run, 1); pet.holdAct = run;
        ian.x = 160 + 130 * sinf(ph - 1.3f); ian.act = cosf(ph - 1.3f) > 0 ? A_RUNR : A_RUNL;
      } else if (t >= 12) ianWalk(ian.x, OUT_R, 12, 13.8f);
      if (at(1.8f)) ianSay(PICK("Chat !", "Tu ne m'auras pas !", "Plus vite que le vent !"), 2.4f);
      if (at(9.5f)) { ianDo(A_HAPPY); catDo(A_HAPPY); ianSay(PICK("Gagné !", "Encore ?"), 2.2f); }
      break;
    }
    case V_IGROOM:
      end = 20; home = -56;
      if (ianWalk(OUT_R, 236, 0, 2)) {} else if (t >= 16) ianWalk(236, OUT_R, 16.5f, 19);
      if (at(2)) { ianDo(A_GROOM); catDo(A_GROOM); ianSay(PICK("Un brin de toilette.", "Tu as une mèche, là.")); }
      if (at(11)) { ianDo(A_PURR); catDo(A_PURR); pet.s.cle = clampf(pet.s.cle + 6); }
      break;
    case V_ISTORM:
      end = 17; home = 56;
      if (ianWalk(OUT_L, 84, 1.5f, 3.2f)) {} else if (t >= 13.5f) ianWalk(84, OUT_L, 13.5f, 16);
      if (at(0.1f)) { pet.show(EV_GUST, 9); catDo(A_LOOK); }
      if (at(3.2f)) {
        ianDo(A_HAPPY); catDo(A_ATTENTION);
        ianSay(pet.iNew ? "Le vent m'a refaite toute neuve !" : PICK("Fffou ! J'apporte le vent !", "Tiens-toi bien, ça souffle !"));
        pet.iNew = false;
      }
      if (at(6.5f)) { strike(250); ianDo(A_ATTENTION); }
      if (at(7.2f)) { catDo(A_HAPPY); ianSay(PICK("Juste un petit éclair.", "Oups. C'est moi."), 2.6f); }
      if (at(10)) { ianDo(A_PURR); catDo(A_PURR); }
      break;
    case V_OCATS: {
      end = 16; center = t < 2 || t > 10;
      if (walk(ONDINE, OUT_L, LEFT, 0, 1.6f)) {}
      else if (t < 10) {
        float ph = (t - 2) * 1.5f;
        if (t > 2) {
          pet.x = 50 * sinf(ph);
          Act run = cosf(ph) > 0 ? A_RUNR : A_RUNL;
          if (pet.act != run && pet.act != A_SLEEP) pet.phase(run, 1); pet.holdAct = run;
          ian.x = 160 + 110 * sinf(ph + 1.2f); ian.act = cosf(ph + 1.2f) > 0 ? A_RUNR : A_RUNL;
        }
        actors[ONDINE].x = 160 + 118 * sinf(ph - 1.2f); actors[ONDINE].flip = cosf(ph - 1.2f) < 0;
        actors[ONDINE].pose = (int)(t * 7) % 2 ? P_WALK_A : P_WALK_B;
      } else if (t < 13) pose(ONDINE, laugh());
      else walk(ONDINE, actors[ONDINE].x, OUT_L, 13, 15.5f);
      if (ianWalk(OUT_R, 250, 0.3f, 2)) {} else if (t >= 13) ianWalk(ian.x, OUT_R, 13, 15);
      if (at(1.6f)) speak(ONDINE, PICK("Les chats ! Attendez-moi !", "Ilun ! Iansã ! On joue ?"));
      if (at(10)) { catDo(A_HAPPY); ianDo(A_HAPPY); speak(ONDINE, PICK("Je vous aime, les chats !", "Vous courez trop vite !")); }
      break;
    }
    case V_MIANSA:
      end = 17; home = -60;
      if (ianWalk(OUT_R, 226, 0, 1.8f)) {} else if (t >= 13.5f) ianWalk(226, OUT_R, 14, 16.2f);
      if (walk(MARINE, OUT_R, 276, 1, 3.2f)) {} else if (t >= 3.2f && t < 13) pose(MARINE, t < 9 ? (uint8_t)M_PET : stand(), true); else walk(MARINE, 276, OUT_R, 13.2f, 15.5f);
      if (at(3.3f)) { ianDo(A_PURR); speak(MARINE, PICK("Ma petite tempête.", "Bonjour, Iansã.")); catDo(A_LOOK); }
      if (at(7)) { catDo(A_ATTENTION); pet.say(PICK("Et moi ?", "Moi aussi !"), 2.4f); }
      if (at(9)) { speak(MARINE, PICK("Mais oui, toi aussi !", "Pas de jaloux.")); catDo(A_PURR); pet.show(EV_HEARTS, 4); }
      break;
    case V_ITEMPEST:
      end = 34; home = 56;
      if (ianWalk(OUT_L, 84, 1, 3)) {} else if (t >= 30) ianWalk(84, OUT_L, 30.5f, 33);
      if (at(0.1f)) { pet.show(EV_GUST, 5); catDo(A_LOOK); }
      if (at(3)) { ianDo(A_ATTENTION); ianSay("Regarde ce que je sais faire !"); }
      if (at(5)) { pet.show(EV_RAIN, 13); ianDo(A_HAPPY); }
      for (float T : {6.0f, 8.4f, 9.1f, 12.0f, 14.5f, 15.0f}) if (at(T)) strike(40 + random(240));
      if (at(8.5f)) { catDo(A_HAPPY); pet.say("Waouh !", 2.4f); }
      if (at(13)) ianSay("Et maintenant, le final…");
      if (at(18)) { pet.show(EV_RAINBOW, 12); ianDo(A_PURR); catDo(A_PURR); pet.s.moo = clampf(pet.s.moo + 15); }
      if (at(21)) pet.say("C'est magnifique, Iansã !", 3);
      if (at(26)) { ianDo(A_HAPPY); catDo(A_HAPPY); }
      break;
    default: end = 0;
  }
  if (center && pet.act != A_RUNL && pet.act != A_RUNR) pet.x += (home - pet.x) * min(1.0f, dt * 3);
  if (t >= end) endVisit();
}

const float COUCH_X = 96, COUCH_UP = 32;
bool couchUp = false;
int couchDir = 0;
int lift = 0;
float slideX();
float catAt() { return pet.x + couch * (COUCH_X - pet.x) + slideX(); }
float couchLift() { float u = (couch - 0.6f) / 0.4f; return u <= 0 ? 0 : COUCH_UP * u + 16 * sinf(PI * u); }
void updateCouch(float dt) {
  bool on = pet.act == A_SLEEP && pet.s.lightsOff && !visit.kind && game.type == G_NONE;
  if (on) { couchUp = true; wake = 0; }
  else if (couchUp) { couchUp = false; if (couch > 0.8f && !pet.busy()) { wake = 1; wakeT = 1.7f; } }
  if (wake == 1) { pet.say("*bâille*", 0.3f); if ((wakeT -= dt) <= 0) wake = 2; }
  else if (wake == 2) { if (couch == 0) { wake = 3; wakeT = 1.7f; } }
  else if (wake == 3) { pet.say("*s'étire*", 0.3f); if ((wakeT -= dt) <= 0) wake = 0; }
  float target = on || wake == 1 ? 1 : 0;
  if (target != couch) couchDir = target > couch ? 1 : -1;
  if (target > couch) couch = min(1.0f, couch + dt / 1.3f);
  else if (target < couch) couch = max(0.0f, couch - dt / 1.1f);
}

uint8_t setLum = 5;
bool setClock = true;
const uint8_t LUM[6] = {0, 28, 64, 110, 176, 255};
void loadSettings() { setLum = constrain(prefs.getUChar("lum", 5), 1, 5); setClock = prefs.getBool("clock", true); lang = prefs.getUChar("lang", 0) ? 1 : 0; }
void setBright(int v) { setLum = constrain(v, 1, 5); prefs.putUChar("lum", setLum); }

enum WifiState : uint8_t { WF_OFF, WF_JOIN, WF_ON, WF_SETUP } wifiState = WF_OFF;
const uint16_t LINK_PORT = 4210;
WiFiUDP linkUdp;
DNSServer wifiDns;
WebServer wifiWeb(80);
char wifiSsid[33] = "", wifiKey[9] = "";
uint32_t wifiT = 0;
bool wifiUp = false, wifiSaved = false;
void handleLine(const char *line, Print &out);

void save();
void otaStart() {
  static bool started = false;
  if (started) return;
  started = true;
  ArduinoOTA.setHostname("ilun");
  ArduinoOTA.setPassword(OTA_PASS);
  ArduinoOTA.onStart([]() {
    save();
    tft.fillRect(40, 90, 240, 60, TFT_BLACK); tft.drawRect(40, 90, 240, 60, TFT_WHITE);
    tft.setTextColor(TFT_WHITE); tft.drawCentreString(lang ? "Updating..." : "Mise a jour...", 160, 106, 1); tft.drawCentreString(lang ? "Do not unplug." : "Ne debranchez pas.", 160, 124, 1);
  });
  ArduinoOTA.onProgress([](unsigned done, unsigned all) { tft.fillRect(60, 140, 200 * done / all, 4, TFT_WHITE); });
  ArduinoOTA.begin();
}

const int NET_N = 4;
struct Net { char ssid[33], pass[64]; } nets[NET_N] = {};
uint32_t netT = 0;
bool netScan = false, netsRead = false;
int netCount() { int n = 0; for (const Net &e : nets) n += e.ssid[0] != 0; return n; }
void netsSave() { prefs.putBytes("nets", nets, sizeof(nets)); }
void netsLoad() {
  if (netsRead) return;
  netsRead = true;
  if (prefs.getBytesLength("nets") == sizeof(nets)) { prefs.getBytes("nets", nets, sizeof(nets)); return; }
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  if (!ssid.length()) return;
  strlcpy(nets[0].ssid, ssid.c_str(), sizeof(nets[0].ssid)); strlcpy(nets[0].pass, pass.c_str(), sizeof(nets[0].pass));
  netsSave();
}
void netKeep(const char *ssid, const char *pass) {
  int at = NET_N - 1;
  netsLoad();
  for (int i = 0; i < NET_N; i++) if (!strcmp(nets[i].ssid, ssid)) { at = i; break; }
  memmove(nets + 1, nets, sizeof(Net) * at);
  strlcpy(nets[0].ssid, ssid, sizeof(nets[0].ssid)); strlcpy(nets[0].pass, pass, sizeof(nets[0].pass));
  netsSave();
}
void netForget(int i) {
  if (i < 0 || i >= NET_N) return;
  memmove(nets + i, nets + i + 1, sizeof(Net) * (NET_N - 1 - i));
  nets[NET_N - 1] = {};
  netsSave();
}
void netBegin(int i) { strlcpy(wifiSsid, nets[i].ssid, sizeof(wifiSsid)); WiFi.begin(nets[i].ssid, nets[i].pass); netT = millis(); netScan = false; }
void netSeek() { WiFi.scanNetworks(true); netScan = true; netT = millis(); }
void netChoose() {
  if (netScan) {
    int n = WiFi.scanComplete(), best = -1, level = -999;
    if (n < 0) { if (millis() - netT > 9000) netBegin(0); return; }
    for (int k = 0; k < n; k++) for (int i = 0; i < NET_N; i++) if (nets[i].ssid[0] && WiFi.SSID(k) == nets[i].ssid && WiFi.RSSI(k) > level) { best = i; level = WiFi.RSSI(k); }
    WiFi.scanDelete();
    netBegin(best < 0 ? 0 : best);
  } else if (netCount() > 1 && millis() - netT > 25000) { WiFi.disconnect(); netSeek(); }
}
void wifiJoin() {
  netsLoad();
  strlcpy(wifiSsid, nets[0].ssid, sizeof(wifiSsid));
  if (!netCount()) { WiFi.mode(WIFI_OFF); wifiState = WF_OFF; return; }
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("ilun");
  WiFi.setAutoReconnect(true);
  if (netCount() > 1) netSeek(); else netBegin(0);
  wifiState = WF_JOIN; wifiUp = false;
}
String htmlSafe(const String &v) { String o = v; o.replace("&", "&amp;"); o.replace("<", "&lt;"); o.replace("\"", "&quot;"); return o; }
void wifiPage() {
  String h = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Ilun</title>"
               "<style>body{font:17px system-ui;background:#1c1a26;color:#efeaff;max-width:22em;margin:2em auto;padding:0 1em}"
               "input,select,button{font:inherit;width:100%;box-sizing:border-box;padding:.6em;margin:.3em 0 1em;border-radius:8px;border:1px solid #544c73;background:#262233;color:#efeaff}"
               "button{background:#7a4fe0;border:0;font-weight:600}h1{color:#ffe066}</style>"
               "<h1>Ilun</h1><p>Choisissez le Wi-Fi de la maison. Il reste dans la carte, rien ne part ailleurs.</p>"
               "<form method=post action=/save><label>Réseau<select name=s>");
  int n = WiFi.scanComplete();
  for (int i = 0; i < n; i++) { String v = htmlSafe(WiFi.SSID(i)); if (v.length()) h += "<option value=\"" + v + "\">" + v + "</option>"; }
  h += F("</select></label><label>Ou son nom<input name=o maxlength=32 autocapitalize=off></label>"
         "<label>Mot de passe<input name=p type=password maxlength=63></label><button>Enregistrer</button></form>");
  wifiWeb.send(200, "text/html", h);
}
void wifiSetup() {
  snprintf(wifiKey, sizeof(wifiKey), "ilun%04u", (unsigned)(esp_random() % 10000));
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("Ilun", wifiKey);
  WiFi.scanNetworks(true);
  wifiDns.start(53, "*", WiFi.softAPIP());
  wifiWeb.on("/save", HTTP_POST, []() {
    String ssid = wifiWeb.arg("o"); ssid.trim();
    if (!ssid.length()) ssid = wifiWeb.arg("s");
    if (!ssid.length() || ssid.length() > 32) { wifiWeb.send(400, "text/plain", "Nom de reseau manquant."); return; }
    netKeep(ssid.c_str(), wifiWeb.arg("p").c_str());
    wifiWeb.send(200, "text/html", F("<meta charset=utf-8><body style='font:17px system-ui;background:#1c1a26;color:#efeaff;padding:2em'>C'est noté. Regardez l'écran d'Ilun."));
    wifiSaved = true; wifiT = millis();
  });
  wifiWeb.onNotFound(wifiPage);
  wifiWeb.begin();
  wifiState = WF_SETUP; wifiT = millis(); wifiSaved = false; wifiUp = false;
}
void wifiStopSetup() { wifiWeb.stop(); wifiDns.stop(); WiFi.softAPdisconnect(true); WiFi.scanDelete(); wifiJoin(); }
void updateWifi() {
  if (wifiState == WF_SETUP) {
    wifiDns.processNextRequest(); wifiWeb.handleClient();
    if (wifiSaved ? millis() - wifiT > 1500 : millis() - wifiT > 300000) wifiStopSetup();
    return;
  }
  if (wifiState == WF_OFF) return;
  bool on = WiFi.status() == WL_CONNECTED;
  if (on && !wifiUp) { configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org"); otaStart(); linkUdp.stop(); linkUdp.begin(LINK_PORT); wifiWeb.begin(); }
  wifiUp = on; wifiState = on ? WF_ON : WF_JOIN;
  if (!on) { netChoose(); return; }
  netScan = false;
  ArduinoOTA.handle(); wifiWeb.handleClient();
  for (int len; (len = linkUdp.parsePacket()) > 0;) {
    char line[24];
    int n = linkUdp.read(line, sizeof(line) - 1);
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) n--;
    line[max(n, 0)] = 0;
    linkUdp.beginPacket(linkUdp.remoteIP(), linkUdp.remotePort());
    handleLine(line, linkUdp);
    linkUdp.endPacket();
  }
}

float hourNow() {
  time_t sec = time(nullptr);
  if (wifiState == WF_OFF || sec < 1500000000) return -1;
  struct tm t;
  localtime_r(&sec, &t);
  return t.tm_hour + t.tm_min / 60.0f;
}
float nightAmt(float h) { return h < 0 ? 0 : h < sunUp - 1.5f || h >= sunDown + 2 ? 1 : h < sunUp ? (sunUp - h) / 1.5f : h < sunDown ? 0 : (h - sunDown) / 2; }
uint16_t skyAt(float h, uint8_t r, uint8_t g, uint8_t b) {
  if (h < 0) return wxTint(rgb(r, g, b));
  const float KEY[8] = {0, sunUp - 1.5f, sunUp - 0.5f, sunUp + 0.5f, sunDown - 0.5f, sunDown + 0.75f, sunDown + 2, 24};
  static const uint8_t KIND[8] = {0, 0, 1, 2, 2, 1, 0, 0};
  const uint8_t col[3][3] = {{20, 26, 58}, {240, 150, 110}, {r, g, b}};
  int i = 0; while (i < 6 && h >= KEY[i + 1]) i++;
  float u = constrain((h - KEY[i]) / (KEY[i + 1] - KEY[i]), 0.0f, 1.0f);
  const uint8_t *a = col[KIND[i]], *c = col[KIND[i + 1]];
  return wxTint(rgb(a[0] + (c[0] - a[0]) * u, a[1] + (c[1] - a[1]) * u, a[2] + (c[2] - a[2]) * u));
}

const uint8_t ROOM_TOTAL = 7, ROOMS_READY = 7;
const char *const ROOM_NAMES[ROOM_TOTAL] = {"Salon", "Cuisine", "Chambre d'Ondine", "Jardin", "Chambre de maman", "Cave", "Toit"};
const uint16_t ROOM_PRICE[ROOM_TOTAL] = {0, 500, 1200, 2500, 4000, 7000, 12000};
const char *const ITEM_NAMES[ITEM_COUNT] = {"Boîte de transport", "Litière", "Jouet", "Robot à croquettes", "Chatière"};
const uint16_t ITEM_PRICE[ITEM_COUNT] = {800, 3000, 4500, 6000, 20000};
const char *const ITEM_LOCK[ITEM_COUNT] = {"après 2 pièces", "", "", "", "toutes les pièces"};
const char *const ITEM_CHEER[ITEM_COUNT] = {"Ma boîte ! En voyage !", "Une litière toute propre !", "Un jouet ! On joue ?", "Des croquettes à volonté !", "Ma chatière ! Je vais où je veux !"};
uint8_t shopPage = 0;
float slide = 0, roomT = 400, gainT = 0;
int8_t slideDir = 0, slideTo = -1;
uint16_t gainN = 0;
bool owns(uint8_t r) { return pet.s.rooms & (1 << r); }
bool canRoam() {
  return !visit.kind && !pet.wantVisit && menu == M_NONE && game.type == G_NONE && !pet.busy() && pet.act != A_SLEEP && couch == 0 && !wake && !slideDir;
}
uint8_t roomCount() { uint8_t n = 0; for (uint8_t r = 0; r < ROOMS_READY; r++) n += owns(r); return n; }
void goRoom(uint8_t r, int8_t dir = 0) {
  if (r == pet.s.room || r >= ROOMS_READY || !owns(r) || slideDir) return;
  slideTo = r; slideDir = dir ? dir : (r > pet.s.room ? 1 : -1);
}
void roomArrow(int8_t dir) {
  for (uint8_t k = 1; k < ROOMS_READY; k++) { uint8_t r = (pet.s.room + ROOMS_READY + dir * k) % ROOMS_READY; if (owns(r)) return goRoom(r, dir); }
}
void updateRooms(float dt) {
  Saved &s = pet.s;
  if (pet.gained) { gainN = pet.gained; pet.gained = 0; gainT = 1.6f; }
  if (gainT > 0) gainT -= dt;
  if (s.room >= ROOMS_READY) s.room = 0;
  if (s.room && !slideDir && (s.lightsOff || (pet.act == A_SLEEP && !pet.has(I_FLAP)) || couch > 0)) { s.room = 0; pet.dirty = true; }
  if (slideDir) {
    slide += slideDir * dt * 340;
    if (slideTo >= 0 && fabsf(slide) > 230) { s.room = slideTo; slideTo = -1; slide = -slideDir * 230; pet.dirty = true; }
    else if (slideTo < 0 && slide * slideDir >= 0) { slide = 0; slideDir = 0; }
    return;
  }
  if (canRoam() && (roomT -= dt) <= 0) {
    roomT = pet.has(I_FLAP) ? 60 + random(120) : 240 + random(360);
    if (roomCount() > 1) { if (s.sat < 35 && owns(1) && s.room != 1) goRoom(1); else roomArrow(random(2) ? 1 : -1); }
  }
}
bool itemOpen(uint8_t i) { return i == I_CRATE ? owns(1) && owns(2) : i == I_FLAP ? roomCount() >= ROOMS_READY : true; }
bool menuFootTap(int x, int y, bool back) {
  if (y < 178 || y >= 204) return false;
  if (back && x >= 30 && x < 118) { menu = M_INFO; return true; }
  if (x >= 202 && x < 292) { menu = M_NONE; return true; }
  return false;
}
void shopTap(int x, int y) {
  Saved &s = pet.s;
  if (menuFootTap(x, y, true)) return;
  if (x >= 36 && x <= 284 && y >= 44 && y < 62) { shopPage = x >= 160; return; }
  int i = (y - 64) / 19;
  if (x < 36 || x > 284 || y < 64 || y >= 178 || i < 0) return;
  if (shopPage) {
    if (i >= ITEM_COUNT || pet.has(i) || !itemOpen(i) || s.embers < ITEM_PRICE[i]) return;
    menu = M_NONE;
    s.embers -= ITEM_PRICE[i]; s.items |= 1 << i; pet.dirty = true;
    if (i == I_FLAP) roomT = 8;
    keepMemo(K_ITEM, i);
    pet.go(A_HAPPY, 2.8f, ITEM_CHEER[i]);
    return;
  }
  i++;
  if (i >= ROOMS_READY || owns(i) || s.embers < ROOM_PRICE[i]) return;
  menu = M_NONE;
  s.embers -= ROOM_PRICE[i]; s.rooms |= 1 << i; pet.dirty = true; keepMemo(K_ROOM, i);
  pet.go(A_HAPPY, 2.4f, "Une nouvelle pièce !"); goRoom(i);
}
float slideX() { return slide; }

struct Bug { const char *name; uint8_t a[7], b[7]; uint8_t r1, g1, b1, r2, g2, b2, move, when, speed, weight, cat; };
const uint8_t BUG_COUNT = 26;
const Bug BUGS[BUG_COUNT] = {
    {"Papillon", {0xC6, 0xEE, 0xEE, 0x6C, 0xEE, 0xC6, 0x00}, {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x00}, 255, 158, 196, 84, 76, 115, 1, 1, 45, 70, 0},
    {"Coccinelle", {0x00, 0x38, 0x7C, 0xFE, 0xFE, 0x7C, 0x00}, {0x10, 0x00, 0x28, 0x00, 0x44, 0x10, 0x00}, 224, 72, 60, 28, 26, 38, 0, 1, 26, 70, 0},
    {"Abeille", {0x00, 0x00, 0xD4, 0xD4, 0xD4, 0x00, 0x00}, {0x18, 0x38, 0x2A, 0x2A, 0x2A, 0x00, 0x00}, 255, 210, 60, 58, 42, 38, 1, 1, 55, 55, 0},
    {"Fourmi", {0x00, 0x00, 0xD6, 0xFE, 0x54, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00}, 90, 58, 48, 28, 26, 38, 0, 0, 30, 70, 0},
    {"Escargot", {0x00, 0x38, 0x7C, 0x7C, 0x38, 0x00, 0x00}, {0x00, 0x80, 0x80, 0x80, 0xC0, 0xFE, 0x00}, 224, 138, 60, 236, 217, 176, 0, 0, 12, 45, 1},
    {"Sauterelle", {0x00, 0x08, 0x14, 0xE4, 0xFE, 0x4A, 0x00}, {0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00}, 108, 191, 74, 28, 26, 38, 2, 0, 50, 45, 0},
    {"Libellule", {0x00, 0xEE, 0xEE, 0x6C, 0x00, 0x00, 0x00}, {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10}, 126, 224, 234, 42, 106, 138, 1, 1, 90, 28, 0},
    {"Mulot", {0x00, 0x0C, 0x1C, 0x7E, 0x7E, 0x24, 0x00}, {0x00, 0x04, 0x00, 0x80, 0x00, 0x00, 0x00}, 154, 132, 116, 255, 158, 196, 0, 0, 80, 28, 1},
    {"Hérisson", {0x28, 0x7C, 0x7E, 0x7E, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x80, 0xFE, 0x44, 0x00}, 106, 74, 54, 236, 217, 176, 0, 2, 18, 20, 1},
    {"Luciole", {0x00, 0x00, 0x00, 0x38, 0x38, 0x38, 0x00}, {0x28, 0x10, 0x38, 0x00, 0x00, 0x00, 0x00}, 255, 242, 122, 58, 52, 80, 1, 2, 30, 50, 0},
    {"Scarabée", {0x00, 0x38, 0x7C, 0x7C, 0x7C, 0x38, 0x00}, {0x44, 0x00, 0x10, 0x92, 0x10, 0x82, 0x00}, 47, 138, 106, 28, 26, 38, 0, 0, 22, 45, 0},
    {"Chenille", {0x00, 0x00, 0x00, 0x54, 0xFE, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x00, 0x00, 0x54, 0x00}, 142, 208, 74, 58, 42, 38, 0, 1, 14, 50, 0},
    {"Bourdon", {0x00, 0x78, 0xD4, 0xD4, 0xD4, 0x78, 0x00}, {0x18, 0x0C, 0x2A, 0x2A, 0x2A, 0x00, 0x00}, 255, 192, 44, 58, 42, 38, 1, 1, 40, 40, 0},
    {"Écureuil", {0x0C, 0x1E, 0xCE, 0xEC, 0x7C, 0x48, 0x00}, {0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00}, 200, 100, 44, 236, 217, 176, 2, 1, 70, 25, 1},
    {"Taupe", {0x00, 0x00, 0x38, 0x7C, 0xFE, 0xFE, 0x00}, {0x00, 0x00, 0x00, 0x80, 0x00, 0x44, 0x00}, 74, 62, 70, 255, 158, 196, 0, 0, 16, 18, 1},
    {"Grenouille", {0x00, 0x44, 0xFE, 0xFE, 0x7C, 0xC6, 0x00}, {0x00, 0x44, 0x00, 0x00, 0x38, 0x00, 0x00}, 88, 184, 90, 28, 26, 38, 2, 0, 40, 35, 1},
    {"Moineau", {0x00, 0x30, 0x7C, 0x3E, 0x1C, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x30, 0x10, 0x14, 0x00}, 154, 106, 70, 236, 217, 176, 1, 1, 75, 55, 2},
    {"Mésange", {0x00, 0x30, 0x7C, 0x3E, 0x1C, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x30, 0x10, 0x14, 0x00}, 74, 140, 220, 255, 224, 102, 1, 1, 85, 40, 2},
    {"Rouge-gorge", {0x00, 0x30, 0x7C, 0x3E, 0x1C, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x30, 0x10, 0x14, 0x00}, 138, 106, 80, 240, 88, 44, 1, 1, 70, 30, 2},
    {"Merle", {0x00, 0x30, 0x7C, 0x3E, 0x1C, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x30, 0x10, 0x14, 0x00}, 42, 38, 50, 255, 154, 26, 1, 1, 80, 35, 2},
    {"Pie", {0x00, 0x30, 0x7C, 0x3E, 0x1C, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x30, 0x10, 0x14, 0x00}, 28, 26, 38, 244, 240, 255, 1, 1, 90, 22, 2},
    {"Chouette", {0x44, 0x7C, 0xFE, 0xFE, 0x7C, 0x38, 0x00}, {0x00, 0x28, 0x00, 0x00, 0x00, 0x44, 0x00}, 138, 106, 74, 255, 210, 60, 1, 2, 50, 20, 2},
    {"Libellule dorée", {0x00, 0xEE, 0xEE, 0x6C, 0x00, 0x00, 0x00}, {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10}, 255, 210, 60, 200, 134, 28, 1, 1, 110, 2, 3},
    {"Escargot sprinter", {0x00, 0x38, 0x7C, 0x7C, 0x38, 0x00, 0x00}, {0x00, 0x80, 0x80, 0x80, 0xC0, 0xFE, 0x00}, 255, 74, 60, 236, 217, 176, 0, 0, 170, 2, 3},
    {"Papillon irisé", {0xC6, 0xEE, 0xEE, 0x6C, 0xEE, 0xC6, 0x00}, {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x00}, 255, 255, 255, 84, 76, 115, 1, 1, 60, 2, 3},
    {"Chouette blanche", {0x44, 0x7C, 0xFE, 0xFE, 0x7C, 0x38, 0x00}, {0x00, 0x28, 0x00, 0x00, 0x00, 0x44, 0x00}, 244, 240, 255, 255, 210, 60, 1, 2, 60, 2, 3},
};
const uint8_t BOOK_ICON[7] = {0xFE, 0x82, 0xBA, 0x82, 0xBA, 0x82, 0xFE};
const uint8_t GARDEN = 3;
const char *const ZOO_PAGES[4] = {"Insectes", "Rongeurs et cie", "Volatiles", "Trésors"};
struct { bool on = false; uint8_t k = 0; int8_t dir = 1; float x = 0, y = 0, t = 0; } bug;
float bugT = 20;
uint32_t zoo = 0;
uint8_t zooPage = 0;
bool canBook() { return pet.s.room == GARDEN && canRoam(); }
float bugY() {
  uint8_t m = BUGS[bug.k].move;
  return m == 1 ? bug.y + sinf(bug.t * 4) * 9 : FLOOR - 12 - (m == 2 ? fabsf(sinf(bug.t * 5)) * 14 : 0);
}
void updateBugs(float dt) {
  if (pet.s.room != GARDEN || slideDir || pet.s.lightsOff) { bug.on = false; return; }
  if (bug.on) { bug.t += dt; bug.x += bug.dir * BUGS[bug.k].speed * dt; if (bug.x < -20 || bug.x > 340) bug.on = false; return; }
  if (visit.kind || menu != M_NONE || game.type != G_NONE || (bugT -= dt) > 0) return;
  bugT = 40 + random(100);
  uint8_t skip = nightAmt(hourNow()) > 0.5f ? 1 : 2;
  int total = 0;
  for (const Bug &b : BUGS) if (b.when != skip) total += b.weight;
  int r = random(total);
  uint8_t k = 0;
  for (uint8_t i = 0; i < BUG_COUNT; i++) {
    if (BUGS[i].when == skip) continue;
    k = i;
    if ((r -= BUGS[i].weight) < 0) break;
  }
  bug.on = true; bug.k = k; bug.dir = random(2) ? 1 : -1; bug.x = bug.dir > 0 ? -16 : 336; bug.y = 60 + random(65); bug.t = 0;
}
bool bugTap(int x, int y) {
  if (!bug.on || abs(x - (int)bug.x) > 24 || abs(y - (int)bugY()) > 24) return false;
  static char line[48];
  bool fresh = !(zoo & (1UL << bug.k)), rare = BUGS[bug.k].cat == 3;
  if (fresh) {
    zoo |= 1UL << bug.k; prefs.putUInt("zoo2", zoo);
    int n = __builtin_popcount(zoo);
    if (rare) keepMemo(K_TREASURE, bug.k);
    if (n == 1 || n == 10 || n == 20 || n == (int)(sizeof(BUGS) / sizeof(BUGS[0]))) keepMemo(K_PAGES, n);
  }
  pet.earn(rare ? (fresh ? 200 : 20) : fresh ? 25 : 3);
  addFx('h', bug.x, bugY() + 10, 1.2f);
  snprintf(line, sizeof(line), rare ? tx("Incroyable ! %s !") : fresh ? tx("Nouveau : %s !") : tx("%s ! Bien vu !"), tx(BUGS[bug.k].name));
  pet.go(A_HAPPY, rare ? 3.2f : 2.6f, line);
  bug.on = false;
  return true;
}
void zooTap(int x, int y) {
  if (menuFootTap(x, y, false) || y >= 178) return;
  if (x < 110) zooPage = (zooPage + 3) % 4; else if (x >= 210) zooPage = (zooPage + 1) % 4;
}

struct { float x = 236, t = 6, textT = 0; int8_t dir = -1; uint8_t mode = 0; const char *text = ""; } andre;
enum { AN_WALK, AN_IDLE, AN_EAT, AN_HIDE };
struct { bool on = false; float x = 0; } berry;
float berryT = 60;
void andreSay(const char *t) { andre.text = t; andre.textT = 3; }
void updateAndre(float dt) {
  if (pet.s.room != GARDEN || slideDir) return;
  if (andre.textT > 0) andre.textT -= dt;
  if (!berry.on && (berryT -= dt) <= 0) { berry.on = true; berry.x = andre.x < 160 ? rnd(190, 285) : rnd(40, 130); }
  if (andre.mode == AN_HIDE) {
    if ((andre.t -= dt) <= 0) { andre.mode = AN_WALK; andre.t = rnd(4, 9); andreSay(PICK("Bonjour, petit.", "Doucement, doucement…", "Tu as vu mes fraises ?", "André, tortue de jardin.")); }
    return;
  }
  if (andre.mode == AN_EAT) {
    if (random(20) == 0) addFx('h', andre.x + rnd(-14, 14), FLOOR - 30, 1.2f);
    if ((andre.t -= dt) <= 0) { berry.on = false; berryT = rnd(90, 240); andre.mode = AN_WALK; andre.t = rnd(4, 9); }
    return;
  }
  if (berry.on) {
    andre.dir = berry.x < andre.x ? -1 : 1; andre.mode = AN_WALK; andre.x += andre.dir * 10 * dt;
    if (fabsf(berry.x - andre.x) < 16) { andre.mode = AN_EAT; andre.t = 3; andreSay(PICK("Miam, une fraise !", "Ma préférée !", "Mmmh… délicieux.")); }
    return;
  }
  if ((andre.t -= dt) <= 0) {
    andre.mode = andre.mode == AN_WALK ? AN_IDLE : AN_WALK;
    andre.t = andre.mode == AN_WALK ? rnd(5, 12) : rnd(2, 6);
    if (andre.mode == AN_WALK && random(5) < 2) andre.dir = -andre.dir;
  }
  if (andre.mode == AN_WALK) { andre.x += andre.dir * 6 * dt; if (andre.x < 44) andre.dir = 1; if (andre.x > 286) andre.dir = -1; }
}
bool andreTap(int x, int y) {
  if (pet.s.room != GARDEN || andre.mode == AN_EAT || abs(x - (int)andre.x) > 30 || y < FLOOR - 32 || y > FLOOR + 2) return false;
  andre.mode = AN_HIDE; andre.t = 1.6f; andre.textT = 0;
  return true;
}

#ifdef ILUN_LAB
#include "lab.h"
#endif

bool canClean() {
  bool marks = false;
  for (const Mark &m : pet.marks) if (m.t > 0) marks = true;
  return marks && !visit.kind && !pet.wantVisit && menu == M_NONE && game.type == G_NONE && !pet.busy() && pet.act != A_SLEEP && couch == 0 && !wake;
}

bool canScold() { return pet.lastDeed == D_BAD && pet.deedT < 12 && menu == M_NONE && game.type == G_NONE && !pet.busy() && !visit.kind; }

void rect(int x, int y, int w, int h, uint16_t c) { band.fillRect(x, y - yo, w, h, c); }
void box(int x, int y, int w, int h, uint16_t fill, uint16_t edge) { rect(x, y, w, h, edge); rect(x + 1, y + 1, w - 2, h - 2, fill); }
void icon(const uint8_t rows[7], int x, int y, uint16_t color, int k = 1, bool flip = false) {
  for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (rows[j] & (0x80 >> (flip ? 6 - i : i))) rect(x + i * k, y + j * k, k, k, color);
}
void drawBugAt(uint8_t k, int x, int y, int size, bool flip) {
  static const uint16_t RAINBOW[6] = {rgb(255, 90, 90), rgb(255, 176, 60), rgb(255, 224, 102), rgb(123, 224, 138), rgb(126, 200, 255), rgb(201, 160, 255)};
  const Bug &b = BUGS[k];
  icon(b.a, x, y, k == 24 ? RAINBOW[(millis() / 160) % 6] : rgb(b.r1, b.g1, b.b1), size, flip); icon(b.b, x, y, rgb(b.r2, b.g2, b.b2), size, flip);
}
void sprite(const Obj &o, int cx, int cy, int k = 2, bool flip = false) {
  int x0 = cx - o.w * k / 2, y0 = cy - o.h * k / 2;
  for (int j = 0; j < o.h; j++) {
    int py = y0 + j * k - yo;
    if (py >= BAND || py + k <= 0) continue;
    for (int i = 0; i < o.w; i++) { char c = o.px[j * o.w + (flip ? o.w - 1 - i : i)]; if (c != '.') band.fillRect(x0 + i * k, py, k, k, objColor(c)); }
  }
}

int glyphs(const char *s, uint8_t *out, int cap) {
  int n = 0;
  s = tx(s);
  for (const uint8_t *p = (const uint8_t *)s; *p && n < cap; p++) {
    if (*p < 0x80) { out[n++] = *p; continue; }
    if (*p == 0xC2 && p[1] == 0xB0) { out[n++] = 0x04; p++; continue; }
    if (*p == 0xC3 && p[1]) {
      static const uint8_t from[] = {0xA9, 0xA8, 0xAA, 0xAB, 0xA0, 0xA2, 0xA7, 0xAE, 0xAF, 0xB4, 0xB9, 0xBB, 0x89, 0x80, 0x82, 0x87, 0x88, 0x8A, 0x8B, 0x8E, 0x8F, 0x94, 0x99, 0x9B, 0xA3, 0x83};
      static const uint8_t to[] = {0x82, 0x8A, 0x88, 0x89, 0x85, 0x83, 0x87, 0x8C, 0x8B, 0x93, 0x97, 0x96, 0x90, 'A', 'A', 0x80, 'E', 'E', 'E', 'I', 'I', 'O', 'U', 'U', 0x01, 'A'};
      uint8_t c = '?';
      for (unsigned k = 0; k < sizeof(from); k++) if (from[k] == p[1]) c = to[k];
      out[n++] = c; p++; continue;
    }
    if (*p == 0xC2 && p[1]) { out[n++] = p[1] == 0xAB ? 0xAE : p[1] == 0xBB ? 0xAF : p[1] == 0xA0 ? ' ' : '?'; p++; continue; }
    if (*p == 0xC5 && p[1] == 0x93) { out[n++] = 'o'; if (n < cap) out[n++] = 'e'; p++; continue; }
    if (*p == 0xE2 && p[1] && p[2]) {
      if (p[1] == 0x80 && p[2] == 0xA6) { for (int k = 0; k < 3 && n < cap; k++) out[n++] = '.'; }
      else if (p[1] == 0x99 && p[2] == 0xA5) out[n++] = 0x03;
      else if (p[1] == 0x80 && p[2] == 0x99) out[n++] = '\'';
      else if (p[1] == 0x80 && (p[2] == 0x93 || p[2] == 0x94)) out[n++] = '-';
      else if (p[1] == 0x80 && p[2] == 0xAF) out[n++] = ' ';
      else out[n++] = '?';
      p += 2; continue;
    }
    out[n++] = '?';
  }
  return n;
}
int textWidth(const char *s, int size = 1) { uint8_t g[64]; return glyphs(s, g, 64) * 6 * size; }
void text(const char *s, int x, int y, uint16_t color, int align = 0, int size = 1) {
  uint8_t g[64];
  int n = glyphs(s, g, 64);
  if (align) x -= n * (align == 2 ? 6 : 3) * size;
  if (y - yo >= BAND || y - yo + 8 * size <= 0) return;
  for (int k = 0; k < n; k++) {
    if (g[k] == 0x03) icon(ICONS[2], x + k * 6 * size, y, color);
    else if (g[k] == 0x01) {
      int gx = x + k * 6 * size, gy = y - yo;
      band.drawChar(gx, gy, 'a', color, color, size);
      for (int c : {1, 4}) band.fillRect(gx + c * size, gy, size, size, color);
      for (int c : {0, 2, 3}) band.fillRect(gx + c * size, gy + size, size, size, color);
    }
    else if (g[k] == 0x04) { int gx = x + k * 6 * size, gy = y - yo; band.fillRect(gx + size, gy, size, size, color); band.fillRect(gx, gy + size, size, size, color); band.fillRect(gx + 2 * size, gy + size, size, size, color); band.fillRect(gx + size, gy + 2 * size, size, size, color); }
    else band.drawChar(x + k * 6 * size, y - yo, g[k], color, color, size);
  }
}
#define Z(NAME, i) (NAME##_Z + pgm_read_dword(&NAME##_AT[i]))
void drawPose(const uint8_t *z, const uint16_t *pal, int cx, int cell, bool flip = false, int w = SPR_W, int h = SPR_H, int foot = 67) {
  int x = cx - w * cell / 2, y = FLOOR - 5 - foot * cell - lift;
  for (int j = 0; j < h; j++) {
    int py = y + j * cell - yo;
    if (py >= BAND) return;
    bool show = py + cell > 0;
    for (int i = 0; i < w;) {
      uint8_t b = pgm_read_byte(z++), v = b & 15;
      int n = (b >> 4) + 1;
      if (show && v) band.fillRect(x + (flip ? w - i - n : i) * cell, py, n * cell, cell, pal[v]);
      i += n;
    }
  }
}
void menuFoot(bool back) {
  if (back) { box(36, 182, 74, 16, BTN, EDGE); text("Retour", 73, 186, PAPER, 1); }
  box(210, 182, 74, 16, BTN, EDGE); text("Fermer", 247, 186, PAPER, 1);
}
void bubbleAt(const char *s, int cx, int by) {
  int w = textWidth(s) + 12, bx = constrain(cx - w / 2, 4, 316 - w);
  box(bx, by, w, 17, PAPER, EDGE);
  text(s, bx + 6, by + 5, INK);
}

void drawAndre(uint32_t now) {
  if (pet.s.room != GARDEN) return;
  int x = lroundf(andre.x + slideX());
  if (berry.on) sprite(OBJ_STRAWBERRY, lroundf(berry.x + slideX()), FLOOR - 9, 2);
  const Obj &o = andre.mode == AN_HIDE ? OBJ_TURTLE_HIDE : andre.mode == AN_WALK && (now / 350) % 2 ? OBJ_TURTLE2 : OBJ_TURTLE1;
  sprite(o, x, FLOOR - 13 + (andre.mode == AN_EAT ? (int)lroundf(sinf(now / 120.0f)) : 0), 3, andre.dir > 0);
  if (andre.textT > 0 && !slideDir) bubbleAt(andre.text, x, FLOOR - 50);
}

#ifdef ILUN_LAB
#include "extras.h"
#endif

void drawScene(uint32_t now) {
  const Saved &s = pet.s;
  bool night = s.lightsOff, playing = game.type != G_NONE;
  int catX = 64 + lroundf(catAt());
  uint8_t room = pet.s.room < ROOMS_READY ? pet.s.room : 0;
  float hr = hourNow();
  float dim = night ? 1 : 0.62f * nightAmt(hr);
#include "decor.h"
#ifdef ILUN_LAB
  static uint8_t zoneRoom = 255, zoneN = 0;
  static int16_t zone[12][4];
  if (room != zoneRoom) {
    zoneRoom = room; zoneN = 0;
    for (uint16_t i = 0; i < DECOR_N[room] && zoneN < 12; i++) {
      Rc d;
      memcpy_P(&d, &DECORS[room][i], sizeof(d));
      if (d.mode == 0 && d.w >= 4) for (int z = 0; z < zoneN; z++) {
        int16_t *q = zone[z];
        if (d.y > q[1] || d.y + d.h < q[1] + q[3] || d.x >= q[0] + q[2] || d.x + d.w <= q[0]) continue;
        if (d.x > q[0]) q[2] = d.x - q[0];
        else if (d.x + d.w < q[0] + q[2]) { q[2] -= d.x + d.w - q[0]; q[0] = d.x + d.w; }
        else q[2] = 0;
      }
      if (d.mode != 1) continue;
      zone[zoneN][0] = d.x; zone[zoneN][1] = max<int>(d.y, 19); zone[zoneN][2] = d.w; zone[zoneN][3] = min<int>(d.y + d.h, FLOOR) - zone[zoneN][1]; zoneN++;
    }
  }
  drawSky(now, zone, zoneN); drawParty(false);
#endif
  drawAndre(now);
  for (const Mark &m : pet.marks) if (m.t > 0) { rect(104 + m.x, FLOOR - 8, 22, 4, rgb(58, 42, 38)); rect(108 + m.x, FLOOR - 10, 14, 8, rgb(58, 42, 38)); }

  int frame;
  if (shown == A_COUNT) {
    float a = atan2f(game.gx - (catX + 96), -(game.gy - 120));
    int k = ((int)lroundf(a / (PI / 8)) + 16) % 16;
    frame = (9 + (k >> 3)) * 8 + (k & 7);
  } else {
    const Anim &an = ANIMS[shown];
    frame = an.sheet * 88 + an.row * 8 + (int)(fmodf(animMs, an.ms) / an.ms * an.frames);
  }
  Stage stage = pet.stage();
  float tt = (now % 600000) / 1000.0f;
  if (shown == A_ASHES) {
    int ax = catX + 96;
    const int pile[4][2] = {{44, 6}, {34, 11}, {22, 16}, {10, 20}};
    for (int i = 0; i < 4; i++) rect(ax - pile[i][0], FLOOR - 2 - pile[i][1], pile[i][0] * 2, pile[i][1], rgb(58 + i * 16, 54 + i * 16, 68 + i * 18));
    for (int i = 0; i < 5; i++) rect(ax - 30 + i * 14 + (i % 2) * 3, FLOOR - 7 - (i * 5) % 11, 3, 3, (int)(tt * 5 + i) % 3 ? ORANGE : YELLOW);
    for (int i = 0; i < 4; i++) { float k = fmodf(tt / 2.2f + i / 4.0f, 1); rect(ax - 12 + i * 8 + sinf(k * 6 + i) * 7, FLOOR - 26 - k * 70, 6 - k * 3, 6 - k * 3, k < 0.5f ? rgb(138, 134, 160) : rgb(90, 86, 104)); }
  } else if (!trip.hide && !gone) { lift = lroundf(couchLift());
    drawPose(Z(SPR, stage * SPR_STAGE + (wake == 1 ? 88 + 8 + 2 : wake == 3 ? 88 + 8 + (wakeT > 0.85f ? 3 : 4) : frame)), catPal, catX + 96, catCell); lift = 0; }
  if (shown == A_BURN) for (int i = 0; i < 14; i++) {
    float k = fmodf(tt * 2 + i * 0.37f, 1);
    rect(catX + 40 + (i * 53) % 112 + sinf(k * 7 + i) * 4, FLOOR - 4 - k * (60 + animMs / 30), 8 - k * 5, 10 - k * 5, k < 0.4f ? YELLOW : k < 0.75f ? ORANGE : rgb(232, 65, 46));
  }
  if (s.cle < 30 && !pet.busy() && catCell == 3) for (int i = 0; i < 4; i++) rect(catX + 52 + i * 26 + sinf(now / 300.0f + i) * 4, 150 + cosf(now / 250.0f + i * 2) * 5, 3, 3, rgb(138, 122, 82));

  int mx = catX + 96, my = mouthY();
  if (shown == A_FIRE && game.type != G_CHASE && catCell == 3) {
    int n = stage == S_BABY ? 1 : stage == S_YOUNG ? 2 + (now / 80) % 2 : 3 + (now / 80) % 3;
    for (int i = 0; i < n; i++) rect(mx + 8 + i * 3, my - 3 - i, 9 + i * 7, 9 + i * 2, i < 2 ? YELLOW : ORANGE);
    rect(mx + 10, my, 12, 4, rgb(255, 243, 176));
  }
  if (shown == A_EAT && animMs < 1800) sprite(*FOOD_OBJ[pet.food], mx, my + 10, animMs < 900 ? 3 : 2);
  if (pet.ev.kind && !playing) {
    float p = 1 - pet.ev.t / pet.ev.dur;
    static const Obj *const GIFTS[5] = {&OBJ_FISH, &OBJ_HEART, &OBJ_BUTTERFLY1, &OBJ_CHILI, &OBJ_BALL};
    static const uint16_t PARTY[5] = {YELLOW, PINK, BLUE, GREEN, LILAC};
    switch (pet.ev.kind) {
      case EV_GIFT: sprite(*GIFTS[pet.ev.arg % 5], mx, FLOOR - 16 + sinf(tt * 5) * 2, 3); break;
      case EV_STAR: {
        int sx = 30 + 260 * p, sy = 24 + 50 * p;
        for (int i = 1; i < 7; i++) rect(sx - i * 6, sy - i, 5, 2, i < 3 ? YELLOW : rgb(140, 120, 70));
        rect(sx - 1, sy - 1, 4, 4, PAPER);
        break;
      }
      case EV_VISITOR: sprite(sinf(tt * 14) > 0 ? OBJ_BUTTERFLY1 : OBJ_BUTTERFLY2, game.gx, game.gy, 2); break;
      case EV_SNOW:
        for (int i = 0; i < 26; i++) rect((i * 53 + (int)(sinf(tt + i) * 6) + 320) % 320, 18 + fmodf(tt * (22 + i % 5 * 5) + i * 41, FLOOR - 22), 2, 2, PAPER);
        break;
      case EV_PETALS:
        for (int i = 0; i < 20; i++) rect((i * 53 + (int)(tt * 18)) % 320, 18 + fmodf(tt * (16 + i % 4 * 5) + i * 41, FLOOR - 22), 3, 2, i % 3 ? PINK : PAPER);
        break;
      case EV_CONFETTI:
        for (int i = 0; i < 30; i++) rect((i * 37 + (int)(sinf(tt * 3 + i) * 5) + 320) % 320, 18 + fmodf(tt * (60 + i % 6 * 12) + i * 29, FLOOR - 22), 3, 3, PARTY[i % 5]);
        break;
      case EV_HEARTS:
        for (int i = 0; i < 8; i++) sprite(OBJ_HEART, 24 + i * 39, 22 + fmodf(tt * (26 + i % 3 * 8) + i * 47, FLOOR - 40), 2);
        break;
      case EV_STARS:
        for (int i = 0; i < 5; i++) {
          float q = fmodf(tt * 0.45f + i * 0.23f, 1);
          int sx = (i * 67) % 200 + 180 * q, sy = 18 + (i * 29) % 40 + 70 * q;
          for (int k = 1; k < 6; k++) rect(sx - k * 6, sy - k * 2, 5, 2, k < 3 ? YELLOW : rgb(140, 120, 70));
          rect(sx - 1, sy - 1, 4, 4, PAPER);
        }
        break;
      case EV_LEAVES:
        for (int i = 0; i < 34; i++) rect((i * 47 + (int)(sinf(tt * 2 + i) * 9) + 320) % 320, 16 + fmodf(tt * (30 + i % 5 * 9) + i * 37, FLOOR - 20), 5, 3, i % 3 == 0 ? YELLOW : i % 3 == 1 ? ORANGE : rgb(196, 110, 60));
        break;
      case EV_GUST:
        for (int i = 0; i < 9; i++) { int gx = (int)(tt * (150 + i * 23) + i * 71) % 400 - 60; rect(gx, 30 + i * 17, 26 + i % 3 * 12, 2, rgb(120, 130, 170)); }
        for (int i = 0; i < 6; i++) rect((int)(tt * 190 + i * 97) % 380 - 30, 60 + i * 21 + sinf(tt * 6 + i) * 10, 5, 3, i % 2 ? GREEN : ORANGE);
        break;
      case EV_RAIN:
        for (int i = 0; i < 40; i++) { int ry = fmodf(tt * 260 + i * 53, FLOOR - 16); rect((i * 37 + ry / 3) % 320, 14 + ry, 2, 7, BLUE); }
        break;
      case EV_RAINBOW: {
        static const uint16_t BOW[5] = {rgb(232, 65, 46), ORANGE, YELLOW, GREEN, BLUE};
        float grow = min(1.0f, (float)p * 6);
        for (int ax = -130; ax <= -130 + 260 * grow; ax += 3) { int ay = sqrtf(130.0f * 130 - (float)ax * ax) * 0.62f; for (int c = 0; c < 5; c++) rect(160 + ax, 120 - ay + c * 4, 3, 4, BOW[c]); }
        break;
      }
      case EV_NOTES:
        for (int i = 0; i < 3; i++) icon(ICONS[5], mx + 44 + i * 16 + sinf(tt * 3 + i) * 4, 112 - fmodf(tt * 22 + i * 23, 64), PARTY[i]);
        break;
      default: break;
    }
  }
  for (const Fx &e : fx) {
    if (e.t <= 0) continue;
    if (e.kind == 'd') { rect(e.x - 2, e.y + 14, 3, 3, PAPER); rect(e.x + 3, e.y + 8, 4, 4, PAPER); box(e.x + 6, e.y - 14, 30, 20, PAPER, EDGE); sprite(OBJ_FISH, e.x + 21, e.y - 4, 2); }
    else if (e.kind == 'z') text("z", e.x + (2.5f - e.t) * 6, e.y - (2.5f - e.t) * 14, rgb(184, 176, 220), 0, e.t < 1.2f ? 2 : 1);
    else sprite(OBJ_HEART, e.x, e.y - (1.6f - e.t) * 26, 2);
  }

  if (playing) {
    for (const auto &it : game.items) if (it.on) sprite(it.bad ? OBJ_DROP : OBJ_FISH, it.x, it.y, 3);
    for (const auto &m : game.moths) if (m.on) sprite(sinf(m.ph * 3) > 0 ? OBJ_BUTTERFLY1 : OBJ_BUTTERFLY2, m.x, m.y, 2);
    for (const auto &b : game.shots) if (b.on) sprite(OBJ_BALL, b.x, b.y, 2);
    box(52, 16, 216, 34, INK, EDGE);
    char line[40];
    if (game.type == G_BREATHE) { snprintf(line, sizeof(line), "%s", tx(GAME_NAMES[game.type])); int w = 40 + 160 * game.k; rect(58, 50, 204, 8, BTN); rect(160 - w / 2, 52, w, 4, LILAC); }
    else snprintf(line, sizeof(line), "%s   %d", tx(GAME_NAMES[game.type]), game.score);
    text(line, 160, 22, YELLOW, 1);
    if (game.type != G_SIMON) rect(60, 34, 200 * game.t / game.dur, 2, YELLOW);
    if (game.label) text(game.label, 160, 38, PAPER, 1);
  }

  if (gone) { char l[44]; snprintf(l, sizeof(l), lang ? "%s is travelling" : "%s est en voyage", myName); box(60, 96, 200, 30, INK, LILAC); text(l, 160, 107, PAPER, 1); }
  if (visit.kind) {
    if (trip.box) sprite(OBJ_CRATE, lroundf(trip.crate), FLOOR - 20, 3);
    if (trip.on) {
      int row;
      const Anim &ia = ianAnim(trip.act, row), &an = trip.same ? ANIMS[trip.act] : ia;
      int f = (int)(fmodf(visit.t * 1000, an.ms) / an.ms * an.frames);
      if (trip.same) drawPose(Z(SPR, trip.stage * SPR_STAGE + an.sheet * 88 + an.row * 8 + f), trip.pal, trip.x, 3);
      else drawPose(Z(IAN, pet.iStage() * IAN_STAGE + row * 8 + f), IAN_PAL, trip.x, 3);
      if (trip.textT > 0) bubbleAt(trip.text, trip.x, 74);
      if (trip.sp && visit.t < trip.spT0 + trip.spD) {
        float cx = 160 + pet.x, u = (visit.t - trip.spT0) * 1.2f, k = u - (int)u, a = (int)u % 2 ? 1 - k : k;
        if (trip.sp == T_SNACK) { sprite(OBJ_FISH, trip.x + 34, FLOOR - 8, 2); sprite(OBJ_FISH, cx - 34, FLOOR - 8, 2); }
        if (trip.sp == T_PLAY) sprite(OBJ_BALL, trip.x + 24 + (cx - 48 - trip.x) * a, FLOOR - 24 - sinf(k * PI) * 56, 2);
      }
    }
    if (trip.away) { char l[44]; snprintf(l, sizeof(l), tx("%s est chez %s"), myName, trip.peer); box(60, 96, 200, 30, INK, LILAC); text(l, 160, 107, PAPER, 1); }
    if (ian.on) {
      int row;
      const Anim &an = ianAnim(ian.act, row);
      drawPose(Z(IAN, pet.iStage() * IAN_STAGE + row * 8 + (int)(fmodf(visit.t * 1000, an.ms) / an.ms * an.frames)), IAN_PAL, ian.x, 3);
      if (ian.textT > 0) bubbleAt(ian.text, ian.x, 74);
    }
    if (bolt > 0) {
      static const int8_t Z[6] = {0, 10, -6, 8, -8, 4};
      for (int k = 0; k < 5; k++) for (int q = 0; q < 6; q++) rect(boltX + Z[k] + (Z[k + 1] - Z[k]) * q / 6, 16 + k * 30 + q * 5, 4, 6, k % 2 ? PAPER : YELLOW);
    }
    uint16_t pal[16];
    memcpy(pal, ONDINE_PAL, sizeof(pal));
    if (visit.pyjama) { pal[ONDINE_TOP] = pal[ONDINE_LEGS] = rgb(238, 228, 204); pal[ONDINE_SHOES] = rgb(214, 180, 110); }
    if (actors[MARINE].on) drawPose(Z(MARINE, actors[MARINE].pose), MARINE_PAL, actors[MARINE].x, 2, actors[MARINE].flip, FAM_W, FAM_H, FAM_FOOT);
    if (actors[ONDINE].on) drawPose(Z(ONDINE, actors[ONDINE].pose), pal, actors[ONDINE].x, 2, actors[ONDINE].flip, FAM_W, FAM_H, FAM_FOOT);
    const Actor &M = actors[MARINE], &O = actors[ONDINE];
    if (visit.sweeping) {
      int hx = M.x + (M.flip ? -48 : 48), hy = 108, bx = visit.broom, by = FLOOR - 10;
      for (int q = 0; q <= 10; q++) rect(hx + (bx - hx) * q / 10 - 1, hy + (by - hy) * q / 10, 3, 9, rgb(150, 104, 62));
      rect(bx - 8, by, 16, 7, rgb(232, 200, 96));
      for (int q = 0; q < 4; q++) rect(bx - 7 + q * 4, by + 3, 1, 4, rgb(184, 148, 58));
    }
    if (M.on && M.textT > 0) bubbleAt(M.text, M.x + (M.x < 160 ? 1 : -1) * (textWidth(M.text) / 2 + 54), 22);
    if (O.on && O.textT > 0) bubbleAt(O.text, O.x, 46);
  }

  if (pet.bubble[0] && !gone && menu == M_NONE && !playing) {
    int w = textWidth(pet.bubble) + 12, bx = constrain(catX + 96 - w / 2, 4, 316 - w), by = visit.kind ? 52 : shown == A_SLEEP ? 84 - lroundf(couchLift()) : 30;
    box(bx, by, w, 17, PAPER, EDGE); rect(bx + w / 2 - 3, by + 16, 6, 3, PAPER);
    text(pet.bubble, bx + 6, by + 5, INK);
  }

  const float values[4] = {s.sat, s.ene, s.moo, s.cle};
  const uint16_t colors[4] = {AMBER, YELLOW, PINK, BLUE};
  for (int i = 0; i < 4; i++) {
    int x = 6 + i * 44;
    uint16_t c = values[i] < 25 && (now / 400) % 2 ? YELLOW : colors[i];
    icon(ICONS[i], x, 6, c);
    for (int j = 0; j < 5; j++) rect(x + 10 + j * 6, 7, 5, 5, values[i] > j * 20 + 4 ? c : BTN);
  }
  { char n[12]; snprintf(n, sizeof(n), "%lu", (unsigned long)s.embers); icon(ICONS[7], 204, 6, ORANGE); text(n, 216, 6, ORANGE);
    float h = setClock ? hourNow() : -1; if (h >= 0) { snprintf(n, sizeof(n), "%02d:%02d", (int)h, (int)(h * 60 + 0.5f) % 60); text(n, 278 - textWidth(n), 6, MUTED); }
    if (wifiState != WF_OFF) {
      static uint32_t seen = 0; static int8_t level = 0;
      if (now - seen > 2000 || !seen) { seen = now | 1; int r = wifiState == WF_ON ? WiFi.RSSI() : -100; level = r > -55 ? 4 : r > -67 ? 3 : r > -78 ? 2 : r > -95 ? 1 : 0; }
      bool blink = (now / 500) % 2;
      for (int i = 0; i < 4; i++) {
        uint16_t c = wifiState == WF_ON ? (i < level ? PAPER : EDGE) : wifiState == WF_SETUP ? (blink ? YELLOW : EDGE) : (blink && i == 0 ? PAPER : EDGE);
        rect(282 + 3 * i, 13 - 2 * i, 2, 2 + 2 * i, c);
      }
    }
    if (gainT > 0) { snprintf(n, sizeof(n), "+%u", gainN); text(n, 250, 22 + (int)((1.6f - gainT) * 8), ORANGE); } }
  if (s.sick && (now / 500) % 2) icon(ICONS[4], 184, 6, GREEN);
  box(296, 4, 18, 13, BTN, EDGE); text("i", 305, 7, PAPER, 1);

  rect(0, BAR, W, 32, INK);
  if (game.type == G_SIMON) {
    for (int i = 0; i < 4; i++) {
      bool lit = game.phase == P_SHOW && game.cur == i && game.pt > 0.2f;
      box(2 + i * 79, BAR + 3, 77, 26, lit ? AMBER : game.phase == P_INPUT ? BTN : rgb(38, 34, 51), EDGE);
      text(MOVE_NAMES[i], 2 + i * 79 + 38, BAR + 12, lit ? INK : PAPER, 1);
    }
  } else if (isTrip()) {
    if (guestReady()) for (int i = 0; i < 4; i++) { static const char *const L[4] = {"Goûter", "Balle", "Cadeau", "Duel"}; box(2 + i * 79.5f, BAR + 3, 77, 26, BTN, YELLOW); text(L[i], 2 + i * 79.5f + 38, BAR + 12, PAPER, 1); }
    else text(trip.away ? (trip.called ? "Il arrive !" : "Touchez l'écran pour le rappeler") : visit.kind == V_FRIEND ? "Un copain est là" : "", 160, BAR + 12, MUTED, 1);
  } else if (playing) {
    text(GAME_HINTS[game.type], 160, BAR + 12, MUTED, 1);
  } else for (int i = 0; i < 5; i++) {
    bool on = (i == 4 && s.lightsOff) || (i == 0 && menu == M_FOOD) || (i == 1 && menu == M_GAMES) || (i == 2 && menu == M_CARE);
    box(2 + i * 127 / 2, BAR + 3, 61, 26, on ? VIOLET : BTN, EDGE);
    text(BUTTONS[i], 2 + i * 127 / 2 + 31, BAR + 12, PAPER, 1);
  }
  if (bug.on) drawBugAt(bug.k, lroundf(bug.x) - 10, lroundf(bugY()) - 10, 3, bug.dir > 0);
  if (canBook()) { box(6, 120, 26, 24, BTN, GREEN); icon(BOOK_ICON, 12, 125, GREEN, 2); }
#ifdef ILUN_LAB
  if (canTrip()) { box(288, 120, 26, 22, BTN, nearCount() ? YELLOW : EDGE); sprite(OBJ_CRATE, 301, 131, 1); }
#endif
  if (canClean()) { box(6, 146, 26, 24, BTN, YELLOW); icon(ICONS[6], 12, 151, YELLOW, 2); }
  if (canScold()) {
    int dy = lroundf(sinf(now / 140.0f) * 2);
    box(232, 150 + dy, 80, 26, ORANGE, YELLOW);
    text("Tsss !!", 272, 159 + dy, INK, 1);
  }

#ifdef ILUN_LAB
  drawParty(true);
#endif
  if (menu == M_FOOD) {
    box(40, 148, 240, 54, INK, LILAC);
    for (int i = 0; i < FOOD_COUNT; i++) {
      box(48 + i * 76, 156, 68, 38, BTN, EDGE);
      sprite(*FOOD_OBJ[i], 48 + i * 76 + 34, 167, 2);
      text(FOOD_NAMES[i], 48 + i * 76 + 34, 180, PAPER, 1);
    }
  }
  if (menu == M_GAMES) {
    box(40, 112, 240, 90, INK, LILAC);
    for (int i = 0; i < 4; i++) { box(46 + (i % 2) * 116, 118 + (i / 2) * 40, 112, 36, BTN, EDGE); text(GAME_NAMES[i + 1], 46 + (i % 2) * 116 + 56, 132 + (i / 2) * 40, PAPER, 1); }
  }
  if (menu == M_CARE) {
    box(78, 148, 164, 54, INK, LILAC);
    for (int i = 0; i < 2; i++) {
      box(86 + i * 76, 156, 68, 38, BTN, EDGE);
      sprite(i ? OBJ_TEA : OBJ_DROP, 86 + i * 76 + 34, 167, 2);
      text(i ? "Tisane" : "Bain", 86 + i * 76 + 34, 180, PAPER, 1);
    }
  }
  if (menu == M_INFO) {
    box(30, 24, 260, 176, INK, LILAC);
    text(myName, 160, 34, YELLOW, 1);
    box(266, 28, 20, 16, BTN, EDGE); text("x", 276, 32, PAPER, 1);
    char line[56];
    if (s.life > 1) snprintf(line, sizeof(line), tx("%s, %.1f j d'éveil, vie %u"), tx(STAGE_NAMES[stage]), s.age / 86400, s.life);
    else snprintf(line, sizeof(line), tx("%s, %.1f jour(s) d'éveil"), tx(STAGE_NAMES[stage]), s.age / 86400);
    text(line, 44, 54, PAPER);
    if (s.sick) { snprintf(line, sizeof(line), tx("Un %s : une tisane ?"), tx(SICK_NAMES[s.sick])); text(line, 44, 67, GREEN); }
    else text("En pleine forme", 44, 67, MUTED);
    text("Caractère :", 44, 84, MUTED);
    const char *words[6];
    int n = pet.describe(words);
    for (int i = 0; i < n; i++) text(words[i], 52 + (i % 2) * 118, 97 + (i / 2) * 13, PAPER);
    text("Complicité du jour", 44, 142, MUTED); rect(160, 143, 110, 8, BTN); rect(160, 143, 1.1f * pet.today, 8, PINK);
    text("Education", 44, 162, MUTED); rect(130, 163, 140, 8, BTN); rect(130, 163, 1.4f * s.disc, 8, BLUE);
#ifdef ILUN_LAB
    box(36, 178, 52, 18, BTN, wifiState == WF_ON ? GREEN : EDGE); text("Wi-Fi", 62, 183, wifiState == WF_ON ? GREEN : PAPER, 1);
    box(92, 178, 66, 18, BTN, EDGE); text("Réglages", 125, 183, PAPER, 1);
    box(162, 178, 56, 18, BTN, LILAC); text("Album", 190, 183, LILAC, 1);
    box(222, 178, 62, 18, BTN, YELLOW); text("Boutique", 253, 183, YELLOW, 1);
    if (weather() >= 0) { static const char *const WXN[6] = {"ciel dégagé", "nuages", "brouillard", "pluie", "neige", "orage"}; if (testWx < 0) snprintf(line, sizeof(line), tx("Dehors : %s, %d°"), tx(WXN[weather()]), wxTemp); else snprintf(line, sizeof(line), tx("Dehors : %s"), tx(WXN[weather()])); text(line, 276, 67, BLUE, 2); }
#else
    box(38, 178, 60, 18, BTN, wifiState == WF_ON ? GREEN : EDGE); text("Wi-Fi", 68, 183, wifiState == WF_ON ? GREEN : PAPER, 1);
    box(104, 178, 86, 18, BTN, EDGE); text("Réglages", 147, 183, PAPER, 1);
    box(196, 178, 86, 18, BTN, YELLOW); text("Boutique", 239, 183, YELLOW, 1);
#endif
  }
  if (menu == M_WIFI) {
    box(30, 24, 260, 176, INK, LILAC);
    text("Wi-Fi", 160, 34, YELLOW, 1);
    char line[56];
    if (wifiState == WF_SETUP) {
      text("1. Sur votre téléphone, rejoignez", 44, 56, PAPER); text("le réseau Wi-Fi :", 58, 69, PAPER);
      text("Ilun", 170, 69, YELLOW);
      snprintf(line, sizeof(line), tx("mot de passe : %s"), wifiKey); text(line, 58, 84, YELLOW);
      text("2. La page de réglage s'ouvre", 44, 104, PAPER); text("(sinon, ouvrez 192.168.4.1)", 58, 117, MUTED);
      text("3. Choisissez le Wi-Fi de la maison", 44, 137, PAPER);
#ifdef ILUN_LAB
      if (blePass) { snprintf(line, sizeof(line), tx("Ou par l'application, code : %06lu"), (unsigned long)blePass); text(line, 44, 154, GREEN); }
#endif
      box(104, 170, 112, 20, BTN, EDGE); text("Annuler", 160, 176, PAPER, 1);
    } else {
      if (wifiState == WF_OFF) text("Pas encore réglé.", 44, 58, PAPER);
      else { snprintf(line, sizeof(line), wifiState == WF_ON ? tx("Relié à %.24s") : tx("Recherche de %.24s"), wifiSsid); text(line, 44, 58, wifiState == WF_ON ? GREEN : PAPER); }
#ifdef ILUN_LAB
      if (wifiState == WF_ON) {
        snprintf(line, sizeof(line), tx("Réglages : %s"), WiFi.localIP().toString().c_str()); text(line, 44, 76, PAPER);
        snprintf(line, sizeof(line), tx("Code de la page : %s"), webCode); text(line, 44, 90, YELLOW);
      }
#else
      if (wifiState == WF_ON) { snprintf(line, sizeof(line), tx("Adresse : %s"), WiFi.localIP().toString().c_str()); text(line, 44, 76, MUTED); }
#endif
      text("Avec le Wi-Fi, Ilun suit Claude", 44, 112, MUTED); text("sans câble vers l'ordinateur.", 44, 125, MUTED);
      box(84, 148, 152, 22, BTN, YELLOW); text(wifiState == WF_OFF ? "Régler le Wi-Fi" : "Ajouter un réseau", 160, 155, YELLOW, 1);
      menuFoot(true);
    }
  }
  if (menu == M_SET) {
    box(30, 24, 260, 176, INK, LILAC);
    text("Réglages", 160, 34, YELLOW, 1);
    text("Luminosité", 44, 54, MUTED);
    box(44, 68, 46, 26, BTN, EDGE); text("-", 67, 77, PAPER, 1);
    box(230, 68, 46, 26, BTN, EDGE); text("+", 253, 77, PAPER, 1);
    for (int i = 0; i < 5; i++) box(104 + i * 23, 72, 19, 18, i < setLum ? YELLOW : BTN, EDGE);
    text("Horloge en haut de l'écran", 44, 124, PAPER);
    box(232, 118, 44, 20, BTN, setClock ? GREEN : EDGE); text(setClock ? "oui" : "non", 254, 124, setClock ? GREEN : MUTED, 1);
#ifdef ILUN_LAB
    text("Veilleuse la nuit", 44, 103, PAPER);
    box(232, 98, 44, 16, BTN, cfg.veil ? GREEN : EDGE); text(cfg.veil ? "oui" : "non", 254, 102, cfg.veil ? GREEN : MUTED, 1);
    box(214, 49, 62, 15, BTN, setAuto ? GREEN : EDGE); text(setAuto ? "auto : oui" : "auto : non", 245, 53, setAuto ? GREEN : MUTED, 1);
    char v[2] = {(char)('0' + setVol), 0};
    text("Son", 44, 148, PAPER);
    box(232, 142, 44, 18, BTN, setVol ? GREEN : EDGE); text(setVol ? v : "muet", 254, 147, setVol ? GREEN : MUTED, 1);
    text(sdOk ? "Lueur au dos  (carte SD : oui)" : "Lueur au dos", 44, 168, PAPER);
    box(232, 162, 44, 18, BTN, setGlow ? GREEN : EDGE); text(setGlow ? "oui" : "non", 254, 167, setGlow ? GREEN : MUTED, 1);
#endif
    box(36, 28, 64, 15, BTN, EDGE); text("Français", 68, 32, PAPER, 1);
    menuFoot(true);
  }
#ifdef ILUN_LAB
  if (menu == M_TRIPS) {
    char l[60] = "";
    int row = 0;
    box(30, 24, 260, 176, INK, LILAC);
    text("Voyages", 44, 30, YELLOW, 0, 2);
    for (const Peer &q : peers) if (alive(q)) { int y = 50 + row++ * 22; box(36, y, 248, 20, BTN, YELLOW); text(q.name, 44, y + 6, PAPER); text("Rendre visite", 276, y + 6, YELLOW, 2); }
    if (!row) text("Aucun copain à portée pour l'instant.", 160, 68, MUTED, 1);
    text("Amis rencontrés", 44, 142, LILAC);
    for (const auto &f : friends) if (f[0] && strlen(l) + strlen(f) + 3 < sizeof(l)) { if (l[0]) strcat(l, ", "); strcat(l, f); }
    text(l[0] ? l : "personne encore", 44, 156, l[0] ? PAPER : MUTED);
    menuFoot(false);
  }
#endif
  if (menu == M_ZOO) {
    char n[48];
    int got = 0, count = 0, row = 0;
    for (uint8_t k = 0; k < BUG_COUNT; k++) { got += (zoo >> k) & 1; count += BUGS[k].cat == zooPage; }
    bool wide = count <= 5;
    box(30, 24, 260, 176, INK, LILAC);
    text("<", 40, 33, LILAC); text(">", 274, 33, LILAC);
    text(ZOO_PAGES[zooPage], 160, 33, YELLOW, 1);
    for (uint8_t k = 0; k < BUG_COUNT; k++) {
      if (BUGS[k].cat != zooPage) continue;
      int x = 40 + (wide ? 0 : row % 2) * 124, y = 48 + (wide ? row : row / 2) * 26;
      bool has = zoo & (1UL << k);
      row++;
      box(x, y, wide ? 242 : 118, 23, INK, has ? (zooPage == 3 ? YELLOW : EDGE) : BTN);
      if (has) { rect(x + 3, y + 2, 18, 19, rgb(184, 212, 232)); drawBugAt(k, x + 5, y + 4, 2, false); text(BUGS[k].name, x + 26, y + 8, PAPER); }
      else text("???", x + 9, y + 8, MUTED);
    }
    snprintf(n, sizeof(n), "%d/%d", got, BUG_COUNT);
    text(n, 44, 186, MUTED); menuFoot(false);
  }
  if (menu == M_SHOP) {
    box(30, 24, 260, 176, INK, LILAC);
    char n[40];
    text("Boutique", 44, 33, YELLOW);
    snprintf(n, sizeof(n), "%lu", (unsigned long)s.embers); icon(ICONS[7], 222, 33, ORANGE); text(n, 234, 33, ORANGE);
    box(36, 44, 122, 17, shopPage ? INK : BTN, shopPage ? BTN : YELLOW); text("Pièces", 97, 49, shopPage ? MUTED : PAPER, 1);
    box(162, 44, 122, 17, shopPage ? BTN : INK, shopPage ? YELLOW : BTN); text("Objets", 223, 49, shopPage ? PAPER : MUTED, 1);
    for (int i = 0; i < (shopPage ? ITEM_COUNT : ROOM_TOTAL - 1); i++) {
      int y = 64 + i * 19, r = i + 1;
      bool has = shopPage ? pet.has(i) : owns(r), open = shopPage ? itemOpen(i) : r < ROOMS_READY;
      uint16_t price = shopPage ? ITEM_PRICE[i] : ROOM_PRICE[r];
      bool ok = open && !has && s.embers >= price;
      box(36, y, 248, 17, ok ? BTN : INK, ok ? YELLOW : BTN);
      text(shopPage ? ITEM_NAMES[i] : ROOM_NAMES[r], 44, y + 5, has || ok ? PAPER : MUTED);
      if (has) snprintf(n, sizeof(n), shopPage ? tx("acquis") : tx("acquise")); else if (open) snprintf(n, sizeof(n), "%u", price); else snprintf(n, sizeof(n), "%s", shopPage ? tx(ITEM_LOCK[i]) : tx("bientôt"));
      text(n, 276 - textWidth(n), y + 5, has ? GREEN : ok ? YELLOW : MUTED);
    }
    menuFoot(true);
  }
  if (canRoam() && roomCount() > 1) {
    box(2, 86, 14, 26, BTN, EDGE); text("<", 9, 95, PAPER, 1);
    box(304, 86, 14, 26, BTN, EDGE); text(">", 311, 95, PAPER, 1);
  }
#ifdef ILUN_LAB
  if (menu == M_ALBUM) drawAlbum();
  if (duel.on) drawDuel();
#endif
}

void render(uint32_t now) {
  for (yo = 0; yo < H; yo += BAND) { drawScene(now); band.pushSprite(0, yo); }
}

bool onCat(int x, int y) { return abs(x - (64 + (int)catAt() + 96)) < 60 && y > 50 && y < FLOOR; }

bool together(uint8_t k, float d) {
  if (!guestReady() || (trip.sp > T_PET && visit.t < trip.spT0 + trip.spD)) return false;
  trip.sp = k; trip.spT0 = visit.t; trip.spD = d;
  if (!(trip.memo & (1 << k))) { trip.memo |= 1 << k; if (k == T_PLAY) pet.earn(3); }
  return true;
}
void tripStroke(int x, int y) {
  if (guestReady() && abs(x - (int)trip.x) < 50 && y > 90 && y < FLOOR) { if (together(T_PET, 2)) addFx('h', trip.x, 110, 1.2f); }
  else if (!trip.hide && onCat(x, y)) { catDo(A_PURR); addFx('h', 160 + pet.x, 96, 1.2f); }
}
void tripTap(int x, int y) {
#ifdef ILUN_LAB
  if (duel.on && visit.kind == V_TRIP) return duelTap();
#endif
  if (visit.kind == V_TRIP) { if (trip.away && trip.back > visit.t + 3.4f) { trip.back = visit.t + 3.4f; trip.called = trip.sendBack = true; } return; }
#ifdef ILUN_LAB
  if (duel.on) return duelTap();
#endif
  if (y < BAR || !guestReady()) return;
  int i = (x - 2) / 80;
  if (i <= 0) { if (together(T_SNACK, 5)) pet.say("Bon appétit !", 2); }
  else if (i == 1) { if (together(T_PLAY, 7)) pet.say("Attrape !", 2); }
#ifdef ILUN_LAB
  else if (i == 2) giveGift();
  else duelStart();
#endif
}

bool infoShut(int x, int y) { return (x >= 254 && y < 52) || x < 30 || x >= 290 || y < 24 || y >= 204; }

void tap(int x, int y) {
  if (pet.sinceVis > 300 && pet.visT > 45) pet.visT = 15 + random(30);
#ifdef ILUN_LAB
  if (swallow) { swallow = 0; return; }
  if (menu == M_ALBUM) return albumTap(x, y);
#endif
  if (isTrip()) return tripTap(x, y);
  if (gone && menu == M_NONE) { if (x > 288 && y < 24) menu = M_INFO; return; }
  if (menu == M_ZOO) return zooTap(x, y);
#ifdef ILUN_LAB
  if (menu == M_TRIPS) return tripsTap(x, y);
#endif
#ifdef ILUN_LAB
  if (menu == M_INFO) { if (y >= 174 && y < 204 && x >= 32 && x < 288) menu = x >= 220 ? M_SHOP : x >= 160 ? M_ALBUM : x >= 90 ? M_SET : M_WIFI; else if (infoShut(x, y)) menu = M_NONE; return; }
#else
  if (menu == M_INFO) { if (y >= 174 && y < 204 && x >= 34 && x < 288) menu = x >= 193 ? M_SHOP : x >= 101 ? M_SET : M_WIFI; else if (infoShut(x, y)) menu = M_NONE; return; }
#endif
  if (menu == M_SET) {
    if (menuFootTap(x, y, true)) return;
    if (y >= 24 && y < 46 && x >= 30 && x < 108) { lang = !lang; prefs.putUChar("lang", lang); }
    else if (y >= 62 && y < 100 && x >= 40 && x < 100) setBright(setLum - 1);
    else if (y >= 62 && y < 100 && x >= 220 && x < 280) setBright(setLum + 1);
    else if (y >= 62 && y < 100 && x >= 100 && x < 220) setBright(1 + (x - 104) / 23);
#ifdef ILUN_LAB
    else if (y >= 96 && y < 115 && x >= 40 && x < 280) { cfg.veil = !cfg.veil; saveCfg(); }
#endif
    else if (y >= 115 && y < 140 && x >= 40 && x < 280) { setClock = !setClock; prefs.putBool("clock", setClock); }
#ifdef ILUN_LAB
    else if (y >= 44 && y < 62 && x >= 205 && x < 285) { setAuto = !setAuto; prefs.putBool("auto", setAuto); }
    else if (y >= 140 && y < 161 && x >= 40 && x < 280) { setVol = (setVol + 1) % 4; prefs.putUChar("vol", setVol); play(S_HAPPY); }
    else if (y >= 161 && y < 182 && x >= 40 && x < 280) { setGlow = !setGlow; prefs.putBool("glow", setGlow); }
#else
    else if (y >= 140 && y < 146 && x >= 40 && x < 280) { setClock = !setClock; prefs.putBool("clock", setClock); }
#endif
    return;
  }
  if (menu == M_WIFI) {
    if (wifiState == WF_SETUP) { if (x >= 96 && x < 224 && y >= 164 && y < 196) { wifiStopSetup(); menu = M_NONE; } return; }
    if (menuFootTap(x, y, true)) return;
    if (x >= 80 && x < 240 && y >= 142 && y < 176) wifiSetup();
    return;
  }
  if (menu == M_SHOP) return shopTap(x, y);
  if (game.type != G_NONE) return tapGame(x, y);
  if (pet.busy()) { menu = M_NONE; if (pet.act == A_ASHES) pet.actT = min(pet.actT, 0.8f); return; }
  if (menu == M_FOOD) {
    int i = (x - 48) / 76;
    if (x >= 48 && y > 156 && y < 194 && i < FOOD_COUNT) pet.feed((Food)i);
    menu = M_NONE; return;
  }
  if (menu == M_GAMES) {
    int c = (x - 46) / 116, r = (y - 118) / 40;
    menu = M_NONE;
    if (x >= 46 && y >= 118 && c < 2 && r < 2) startGame((GameType)(r * 2 + c + 1));
    return;
  }
  if (menu == M_CARE) {
    int i = (x - 86) / 76;
    menu = M_NONE;
    if (x >= 86 && y > 156 && y < 194 && i < 2) { if (i) pet.tea(); else pet.wash(); }
    return;
  }
  if (canRoam() && (bugTap(x, y) || andreTap(x, y))) return;
  if (canBook() && x < 40 && y >= 116 && y < 146) { menu = M_ZOO; return; }
#ifdef ILUN_LAB
  if (canTrip() && x >= 280 && y >= 116 && y < 144) { menu = M_TRIPS; return; }
#endif
  if (canRoam() && roomCount() > 1 && y >= 78 && y < 116 && (x < 24 || x >= 296)) return roomArrow(x < 24 ? -1 : 1);
  if (canClean() && x < 40 && y >= 138 && y < 178) { cleanWho = MARINE; pet.wantVisit = V_CLEAN; return; }
  if (canScold() && x >= 228 && x < 316 && y >= 144 && y < 182) { pet.scold(); return; }
  if (y >= BAR) {
    switch (constrain((x - 2) * 2 / 127, 0, 4)) {
      case 0: menu = M_FOOD; break;
      case 1: if (pet.canPlay()) menu = M_GAMES; break;
      case 2: menu = M_CARE; break;
      case 3: pet.praise(); break;
      case 4: pet.lights(); break;
    }
    return;
  }
  if (x > 288 && y < 24) { menu = M_INFO; return; }
  if (onCat(x, y)) pet.poke();
}

void readTouch() {
  static int sx, sy, misses = 0;
  static float stroke = 0;
  if (touch.tirqTouched() && touch.touched()) {
    TS_Point p = touch.getPoint();
    int x = constrain(map(p.x, T_X0, T_X1, 0, W - 1), 0, W - 1), y = constrain(map(p.y, T_Y0, T_Y1, 0, H - 1), 0, H - 1);
    misses = 0;
    if (!finger.down) { finger.down = true; sx = finger.x = x; sy = finger.y = y; stroke = 0; return; }
    if (isTrip()) { stroke += hypotf(x - finger.x, y - finger.y); if (stroke > 45) { stroke = 0; tripStroke(x, y); } }
    else if (onCat(x, y) && menu == M_NONE && game.type == G_NONE && !pet.busy()) {
      stroke += hypotf(x - finger.x, y - finger.y);
      if (stroke > 45) { stroke = 0; pet.pet(); }
    }
    finger.x = x; finger.y = y;
  } else if (finger.down && ++misses >= 2) {
    finger.down = false;
    if (hypotf(finger.x - sx, finger.y - sy) < 12) tap(finger.x, finger.y);
  }
}

void handleLine(const char *line, Print &out) {
  if (!strcmp(line, "PING")) out.println("PONG ilun 5");
#ifdef ILUN_LAB
  else if (!strcmp(line, "LDR")) out.println((int)ldr);
  else if (!strcmp(line, "STAT")) out.printf("v%s away=%d dark=%d off=%d glow=%d claude=%d act=%d sat=%d sick=%d vis=%d visit=%d since=%d\r\n", FW_VERSION, gone, pet.s.lightsOff, screenOff, setGlow, pet.claude, pet.act, (int)pet.s.sat, pet.s.sick, (int)pet.visT, visit.kind, (int)pet.sinceVis);
  else if (extrasLine(line, out)) {}
  else if (!strncmp(line, "NAME ", 5) && line[5]) { strlcpy(myName, line + 5, sizeof(myName)); prefs.putString("name", myName); out.println("OK"); }
#endif
  else if (!strncmp(line, "C:", 2)) {
    lastClaude = millis();
    const char *v = line + 2;
    if (!gone) pet.claudeEvent(!strcmp(v, "work") ? C_WORKING : !strcmp(v, "wait") ? C_WAITING : !strcmp(v, "error") ? C_ERROR : C_NONE);
  }
}
void readSerial() {
  static char line[24];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { if (n < sizeof(line) - 1) line[n++] = c; continue; }
    line[n] = 0; n = 0;
    handleLine(line, Serial);
  }
  if (pet.claude != C_NONE && millis() - lastClaude > 90000) pet.claude = C_NONE;
}

void morning() {
  if (!pet.s.lightsOff || pet.s.lastTouch < 3 * 3600 || pet.busy()) return;
  float h = hourNow();
  if (h < 0 ? pet.s.lastTouch < 10 * 3600 : (h < 7.5f || h >= 20)) return;
  pet.s.lightsOff = 0; pet.dirty = true;
  pet.phase(A_IDLE, 2.6f, PICK("Mmh… bonjour !", "Bien dormi !"));
}

uint32_t splashT = 0;
bool splashDrawn = false;
void splashStart() { splashT = (millis() + 1500) | 1; splashDrawn = false; }
bool splash(uint32_t now) {
  if (!splashT) return false;
  if ((int32_t)(now - splashT) >= 0) { splashT = 0; return false; }
  if (!splashDrawn) {
    const int k = 6, x0 = (W - LOGO_W * k) / 2, y0 = (H - LOGO_H * k) / 2 - 14;
    tft.fillScreen(rgb(21, 19, 28));
    for (int y = 0; y < LOGO_H; y++) for (int x = 0; x < LOGO_W; x++) {
      char c = pgm_read_byte(&LOGO[y * LOGO_W + x]);
      if (c != ' ') tft.fillRect(x0 + x * k, y0 + y * k, k, k, c == 'o' ? rgb(255, 201, 40) : c == '^' ? rgb(255, 143, 177) : PAPER);
    }
    const int cx = (W - AKAZIAS_W) / 2, ly = H - AKAZIAS_H - 8;
    tft.setSwapBytes(true);
    tft.pushImage(cx, ly, AKAZIAS_W, AKAZIAS_H, AKAZIAS);
    tft.setSwapBytes(false);
    tft.setTextDatum(BR_DATUM); tft.setTextColor(rgb(150, 141, 186)); tft.drawString("v" FW_VERSION, W - 5, H - 4, 1); tft.setTextDatum(TL_DATUM);
    splashDrawn = true;
  }
  return true;
}

void save() { if (gone) { pet.dirty = false; lastSave = millis(); return; }
  prefs.putBytes("pet", &pet.s, sizeof(Saved)); prefs.putFloat("vis", pet.visT); pet.dirty = false; lastSave = millis(); }
void load() {
  Saved d;
  size_t len = prefs.getBytesLength("pet");
  const size_t V4 = offsetof(Saved, embers);
  if (len == sizeof(Saved) && prefs.getBytes("pet", &d, sizeof(Saved)) && d.v == 5) pet.s = d;
  else if (len == V4 && (d = Saved(), prefs.getBytes("pet", &d, V4)) && d.v == 4) { d.v = 5; d.rooms = 1; pet.s = d; save(); }
#ifdef ILUN_LAB
  else if (sdRestore(d)) { pet.s = d; save(); }
#endif
  else { pet.birth(); save(); }
}

void setup() {
  Serial.begin(115200);
  for (int pin : {PIN_LED_R, PIN_LED_G, PIN_LED_B}) { pinMode(pin, OUTPUT); digitalWrite(pin, HIGH); }
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  pinMode(PIN_BACKLIGHT, OUTPUT); digitalWrite(PIN_BACKLIGHT, HIGH);
  band.setColorDepth(16);
  band.createSprite(W, BAND);
  touchSpi.begin(T_CLK, T_MISO, T_MOSI, T_CS);
  touch.begin(touchSpi);
  touch.setRotation(1);
  randomSeed(esp_random());
  prefs.begin("chat", false);
  zoo = prefs.getUInt("zoo2", prefs.getUShort("zoo", 0));
  load();
  pet.visT = constrain(prefs.getFloat("vis", 300), 20.0f, 1200.0f);
  if (prefs.isKey("away")) { gone = true; prefs.getString("away", goneId, sizeof(goneId)); }
  loadSettings();
#ifdef ILUN_LAB
  labSetup(); extrasSetup();
#endif
  wifiJoin();
  pet.wake();
  splashStart();
  lastFrame = lastSave = millis();
}

void loop() {
  uint32_t now = millis();
  float dt = min(1.0f, (now - lastFrame) / 1000.0f);
  lastFrame = now;
  readTouch();
  readSerial();
  updateWifi();

  if (game.type != G_NONE) updateGame(dt);
  else if (gone) { pet.act = A_IDLE; }
  else { pet.company = visit.kind != V_NONE; pet.tick(dt); morning(); updateVisit(dt); updateCouch(dt); updateRooms(dt); updateBugs(dt); updateAndre(dt); }
  catCell = 3;

  Act want = game.type != G_NONE ? game.anim : slideDir ? (slideDir > 0 ? A_RUNR : A_RUNL) : wake == 1 || wake == 3 ? A_SLEEP : couch > 0 && couch < 1 ? (couchDir > 0 ? A_RUNR : A_RUNL) : pet.act;
  if (game.type == G_NONE && pet.ev.kind == EV_VISITOR && pet.act == A_LOOK) {
    float p = 1 - pet.ev.t / pet.ev.dur;
    game.gx = pet.ev.arg ? 332 - 344 * p : -12 + 344 * p; game.gy = 72 + sinf(p * 20) * 12;
    want = A_COUNT;
  }
  memcpy(catPal, SPR_PAL, sizeof(catPal));
  if (int hue = pet.rainbow > 0 ? 1 + (now / 350) % 5 : (pet.s.hue + pet.tint) % 6) { catPal[SPR_WING] = WINGS[hue][0]; catPal[SPR_WING_DK] = WINGS[hue][1]; }
  if (want != shown) { shown = want; animMs = 0; }
  animMs += dt * 1000;
  for (Fx &e : fx) if (e.t > 0) e.t -= dt;
  if (shown == A_SLEEP && !wake && random(100) < 4) addFx('z', 64 + catAt() + 88, 112 - couchLift(), 2.5f);
  if (shown == A_SLEEP && !wake && pet.qn == 0 && random(4000) < 3) addFx('d', 64 + catAt() + 96, 100 - couchLift(), 4);
  if (shown == A_PURR && random(100) < 12) addFx('h', 64 + pet.x + 96 + random(-50, 50), 90, 1.6f);

  int bl = pet.s.lightsOff ? min<int>(70, LUM[setLum]) : LUM[setLum];
#ifdef ILUN_LAB
  labLoop(now); extrasLoop(now, dt);
  if (screenOff) bl = 0;
  else if (veilOn) bl = min(bl, 5);
  else if (setAuto && roomDark) bl = min<int>(DARK_LUM, bl);
#endif
  static int blWas = -1;
  if (bl != blWas) {
    if (bl == 0) tft.writecommand(0x28);
    else if (blWas == 0) tft.writecommand(0x29);
    analogWrite(PIN_BACKLIGHT, bl);
    blWas = bl;
  }
  if (!splash(now)) render(now);

  if ((pet.dirty && now - lastSave > 15000) || now - lastSave > 300000) save();
  int spare = 50 - (int)(millis() - now);
  if (spare > 0) delay(spare);
}
