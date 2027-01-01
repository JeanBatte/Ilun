#pragma once
#include <Arduino.h>

enum Act : uint8_t { A_IDLE, A_RUNR, A_RUNL, A_ATTENTION, A_HAPPY, A_FAIL, A_WAITING, A_WORK, A_LOOK,
                     A_EAT, A_SLEEP, A_PURR, A_GROOM, A_SULK, A_ASK, A_FIRE, A_BURN, A_ASHES, A_COUNT };
enum Trait : uint8_t { GREEDY, PLAYFUL, CUDDLY, STUBBORN, FEARFUL, TRAIT_COUNT };
enum Food : uint8_t { FISH, CHILI, BROCCOLI, TEA, FOOD_COUNT = TEA };
enum Claude : uint8_t { C_NONE, C_WORKING, C_WAITING, C_ERROR };
enum Deed : uint8_t { D_NONE, D_GOOD, D_BAD };
enum Stage : uint8_t { S_BABY, S_YOUNG, S_ADULT, S_ELDER };
enum Sick : uint8_t { K_NONE, K_COLD, K_TUMMY };
enum Event : uint8_t { EV_NONE, EV_GIFT, EV_STAR, EV_VISITOR, EV_SNOW, EV_PETALS, EV_CONFETTI, EV_HEARTS, EV_NOTES, EV_STARS, EV_LEAVES, EV_GUST, EV_RAIN, EV_RAINBOW };
enum Visit : uint8_t { V_NONE, V_HELLO, V_MPET, V_PLAY, V_DANCE, V_READ, V_STORY, V_JAZZ, V_CUDDLE, V_DOLL, V_COURAGE, V_LEAVES, V_BALLET, V_FAMILY, V_CLEAN,
                       V_IPASS, V_INAP, V_ICHASE, V_IGROOM, V_ISTORM, V_OCATS, V_MIANSA, V_ITEMPEST, V_TRIP, V_FRIEND };
enum Quirk : uint8_t { Q_COLLECT, Q_SINGER, Q_DANCER, Q_DREAMER, Q_JOKER, QUIRK_COUNT };
enum DayMood : uint8_t { DM_NORMAL, DM_PLAYFUL, DM_CUDDLY, DM_CHATTY, DM_DREAMY, DM_COUNT };

static const char *const FOOD_NAMES[FOOD_COUNT] = {"Poisson", "Piment", "Brocoli"};
static const float FOOD_SAT[FOOD_COUNT] = {30, 18, 24};
static const char *const STAGE_NAMES[4] = {"chaton", "jeune chat", "adulte", "vieux sage"};
static const char *const SICK_NAMES[3] = {"", "petit rhume", "ventre trop plein"};
static const float STAGE_END[3] = {120, 600, 6600}, REBIRTH_H = 7800;
struct StageMod { float learn, hun, tire, move, mis, cal; };
static const StageMod MODS[4] = {{2.0f, 1.3f, 1.4f, 1.2f, 0.6f, 1.3f}, {1.2f, 1.1f, 1.1f, 1.4f, 1.5f, 1.0f},
                                 {0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f}, {0.2f, 0.8f, 1.3f, 0.4f, 0.3f, 1.4f}};

static inline float rnd() { return random(0, 100000) / 100000.0f; }
static inline float rnd(float a, float b) { return a + rnd() * (b - a); }
enum Item : uint8_t { I_CRATE, I_LITTER, I_TOY, I_FEEDER, I_FLAP, ITEM_COUNT };
static inline float clampf(float v, float a = 0, float b = 100) { return v < a ? a : v > b ? b : v; }
#define PICK(...) ([]() -> const char * { static const char *const o[] = {__VA_ARGS__}; return o[random(sizeof(o) / sizeof(o[0]))]; }())

struct Saved {
  uint8_t v;
  float age;
  float total;
  float sat, ene, moo, cle;
  float bond, disc;
  float tr[TRAIT_COUNT];
  float likes[FOOD_COUNT];
  float lastTouch;
  float sickH, neglect, stuffed;
  float iAge;
  float nextDaily, nextRare;
  uint16_t life, gifts;
  uint8_t lightsOff, sick, quirk, hue, bondMiles, hourMiles;
  uint32_t embers;
  uint16_t items;
  uint8_t rooms, room;
};

static_assert(sizeof(Saved) == 116 && offsetof(Saved, embers) == 108 && offsetof(Saved, life) == 96, "travel layout");
struct Mark { float x, t; };
struct Step { Act a; float t; const char *text; };

class Pet {
 public:
  Saved s;
  Act act = A_IDLE;
  float actT = 2, x = 0, deedT = 999, pets = 0, bubbleT = 0, desk = 0, surT = 400, visT = 300, sinceVis = 999;
  Deed lastDeed = D_NONE;
  bool absent = false, company = false;
  Stage seen = S_BABY;
  bool napping = false, dirty = false;
  Claude claude = C_NONE;
  Food food = FISH;
  DayMood day = DM_NORMAL;
  uint8_t tint = 0;
  float rainbow = 0;
  Visit wantVisit = V_NONE;
  bool hold = false;
  Act holdAct = A_IDLE;
  uint16_t dIdle = 0, dCare = 0, dClaude = 0, gained = 0;
  uint8_t dGames = 0, dBreath = 0;
  float idleAcc = 0;
  void earn(int n) { s.embers += n; gained += n; dirty = true; }
  float today = 0, sleepT = 0, prevTouch = 0;
  bool iNew = false;
  float cleanT = 0;
  struct { Event kind = EV_NONE; float t = 0, dur = 1; uint8_t arg = 0; } ev;
  char bubble[72] = "";
  Mark marks[4] = {};
  Step queue[8];
  uint8_t qn = 0;

  void birth() {
    s = Saved();
    s.v = 5; s.rooms = 1; s.life = 1; s.nextDaily = rnd(2, 8) * 3600; s.nextRare = rnd(150, 400) * 3600; s.sat = 70; s.ene = 85; s.moo = 70; s.cle = 95; s.bond = 15; s.disc = 25;
    for (float &t : s.tr) t = rnd(0.15f, 0.85f);
    s.likes[FISH] = rnd(0.2f, 1); s.likes[CHILI] = rnd(-0.6f, 1); s.likes[BROCCOLI] = rnd(-1, 0.3f);
    s.quirk = random(QUIRK_COUNT);
    act = A_IDLE; actT = 2; x = 0; seen = S_BABY; dirty = true;
  }
  void wake() {
    seen = stage();
    day = random(100) < 45 ? DM_NORMAL : (DayMood)random(1, DM_COUNT);
    surT = rnd(120, 900);
    static const char *const HELLO[DM_COUNT] = {"Coucou ! Content de te voir.", "Coucou ! On joue aujourd'hui ?", "Te voilà ! Un câlin ?",
                                                "Bonjour ! J'ai plein de choses à dire.", "Bonjour… j'ai fait un beau rêve."};
    if (s.lightsOff) phase(A_SLEEP, 6); else phase(A_ATTENTION, 2.8f, HELLO[day]);
  }

  Stage stage() const { float h = s.age / 3600; return h < STAGE_END[0] ? S_BABY : h < STAGE_END[1] ? S_YOUNG : h < STAGE_END[2] ? S_ADULT : S_ELDER; }
  Stage iStage() const { float h = s.iAge / 3600; return h < STAGE_END[0] ? S_BABY : h < STAGE_END[1] ? S_YOUNG : h < STAGE_END[2] ? S_ADULT : S_ELDER; }
  const StageMod &mod() const { return MODS[stage()]; }
  void learn(Trait t, float d) { s.tr[t] = clampf(s.tr[t] + d * mod().learn, 0, 1); }
  void school(float d) { s.disc = clampf(s.disc + d * max(0.5f, mod().learn)); }
  bool has(uint8_t i) const { return s.items & (1 << i); }
  bool busy() const { return act == A_BURN || act == A_ASHES; }
  void say(const char *text, float t = 2.6f) { strlcpy(bubble, text, sizeof(bubble)); bubbleT = t; }
  void phase(Act a, float t, const char *text = nullptr) { act = a; actT = t; if (text) say(text, min(t + 0.4f, 3.2f)); }
  void go(Act a, float t, const char *text = nullptr) { if (busy()) return; qn = 0; phase(a, t, text); }
  void then(Act a, float t, const char *text = nullptr) { if (qn < 8) queue[qn++] = {a, t, text}; }
  void show(Event kind, float dur, uint8_t arg = 0) { ev.kind = kind; ev.t = ev.dur = dur; ev.arg = arg; }
  void deed(Deed d) { lastDeed = d; deedT = 0; }
  void reborn() {
    s.age = 0; s.life++; s.hue = (s.hue + 1 + random(4)) % 6; s.sick = K_NONE; s.sat = 80; s.ene = 90; s.cle = 100; s.moo = 85; s.disc *= 0.5f;
    for (Mark &m : marks) m.t = 0;
    x = 0; seen = S_BABY; tint = 0; dirty = true;
    show(EV_CONFETTI, 5);
    phase(A_HAPPY, 3, "Me revoilà ! ♥");
  }
  void sicken(Sick k) {
    s.sick = k; s.sickH = 8; s.neglect = 0; s.stuffed = 0;
    go(A_FAIL, 1.6f, k == K_COLD ? PICK("Atchoum !", "Snif.", "Atchi !") : PICK("Gloups.", "Burp. Pardon !", "Ouf, trop mangé."));
  }

  void tick(float dt, float speed = 1) {
    float h = dt * speed / 3600;
    bool asleep = act == A_SLEEP;
    const StageMod &m = mod();
    if (s.lastTouch < prevTouch) { today = clampf(today + 6); if (dCare < 60) { dCare += 3; earn(3); } }
    if (asleep) sleepT += dt * speed;
    else {
      if (sleepT > 3600) { today = 0; dIdle = dCare = dClaude = 0; dGames = dBreath = 0; }
      sleepT = 0;
      if ((idleAcc += dt) >= 60) { idleAcc -= 60; if (dIdle < 240) { dIdle++; earn(1); } }
    }
    s.iAge += dt * speed;
    if (s.iAge / 3600 >= REBIRTH_H) { s.iAge = 0; iNew = true; }
    s.age += dt * speed; s.total += dt * speed; s.lastTouch += dt * speed; prevTouch = s.lastTouch; deedT += dt; desk += dt * speed; surT -= dt; sinceVis += dt; if (act != A_SLEEP) visT -= dt;
    pets = max(0.0f, pets - dt / 6);
    s.sat = clampf(s.sat - h * 9 * m.hun * (1 + 0.6f * s.tr[GREEDY]) * (asleep ? 0.5f : 1), has(I_FEEDER) ? 40 : 8);
    s.ene = clampf(s.ene + h * (asleep ? 80 : -6 * m.tire * (1 + 0.4f * s.tr[PLAYFUL]) * (s.sick ? 1.5f : 1)));
    s.cle = clampf(s.cle - h * 4, has(I_LITTER) ? 45 : 0);
    float target = 62 + (s.bond - 50) * 0.3f;
    if (s.sat < 30) target -= 12;
    if (s.ene < 20) target -= 6;
    if (s.cle < 30) target -= 6;
    if (s.sick) target -= 6;
    float d = target - s.moo, step = min(fabsf(d), h * 18);
    s.moo = clampf(s.moo + (d > 0 ? step : -step), 35);

    s.neglect = max(0.0f, s.neglect + (s.cle < 20 ? h : -h));
    s.stuffed = max(0.0f, s.stuffed - h / 2);
    if (!s.sick && s.neglect > 3 && !busy()) sicken(K_COLD);
    if (s.sick && (s.sickH -= h) <= 0) { s.sick = K_NONE; if (!asleep) go(A_HAPPY, 2, "Ça va mieux !"); }

    if (!asleep && !busy()) {
      Stage st = stage();
      if (st != seen) { seen = st; show(EV_CONFETTI, 4); go(A_HAPPY, 3, st == S_ELDER ? "Me voilà sage !" : "J'ai grandi !"); dirty = true; }
      else if (s.age / 3600 >= REBIRTH_H && !hold) { x = 0; qn = 0; phase(A_BURN, 3.5f, "À tout de suite ! ♥"); }
      else if (desk > 3000) {
        desk = 0;
        go(A_ATTENTION, 3, PICK("Petite pause ? Étire-toi !", "Un verre d'eau ?", "Regarde au loin 20 s.", "Respire un coup avec moi ?"));
      } else milestones();
    }

    if (bubbleT > 0 && (bubbleT -= dt) <= 0) bubble[0] = 0;
    if (ev.kind && (ev.t -= dt) <= 0) ev.kind = EV_NONE;
    if (rainbow > 0) rainbow -= dt;
    if (cleanT > 0 && (cleanT -= dt) <= 0 && !hold && !wantVisit) wantVisit = V_CLEAN;
    for (Mark &mk : marks) if (mk.t > 0) mk.t -= dt;
    if (act == A_RUNR) x = min(56.0f, x + (qn ? 80 : 34) * dt);
    if (act == A_RUNL) x = max(-56.0f, x - (qn ? 80 : 34) * dt);
    if ((actT -= dt) <= 0) {
      if (act == A_BURN) phase(A_ASHES, 7);
      else if (act == A_ASHES) reborn();
      else if (qn) { Step st = queue[0]; qn--; for (int i = 0; i < qn; i++) queue[i] = queue[i + 1]; phase(st.a, st.t, st.text); }
      else choose();
    }
  }

  void choose() {
    const StageMod &m = mod();
    if (absent) return phase(A_IDLE, 3);
    if (s.lightsOff || s.ene < 15 || (napping && s.ene < 60)) {
      napping = !s.lightsOff && s.ene < 60;
      return phase(A_SLEEP, 6);
    }
    napping = false;
    if (act == A_SLEEP) return phase(A_IDLE, 2, PICK("Mmh… bonjour !", "*bâille*", "Bien dormi !"));
    if (s.sick && rnd() < 0.2f) return phase(A_FAIL, 1.6f, s.sick == K_COLD ? PICK("Atchoum !", "Snif.", "Atchi !") : PICK("Gloups.", "Burp. Pardon !"));
    if (hold) return phase(holdAct, 1.2f);
    bool hungry = s.sat < 20;
    if (!hungry && !s.sick && claude != C_WAITING) {
      if (s.total >= s.nextRare) { s.nextRare = s.total + rnd(450, 700) * 3600; dirty = true; return special(true); }
      if (s.total >= s.nextDaily) { s.nextDaily = s.total + rnd(18, 30) * 3600; dirty = true; return special(false); }
    }
    if (visT <= 0 && !s.sick && claude != C_WAITING) return surprise(true);
    if (!hungry && claude == C_WORKING && rnd() < 0.7f)
      return phase(A_WORK, 5, rnd() < 0.2f ? PICK("Tu gères !", "Belle avancée.", "Bonne équipe, nous deux.", "Ça prend forme !") : nullptr);
    if (!hungry && claude == C_WAITING && rnd() < 0.65f)
      return phase(A_WAITING, 2.4f, PICK("Claude a une question.", "On a besoin de toi !", "Psst… par ici."));
    if (surT <= 0 && !hungry && !s.sick) { surT = rnd(360, 2700) * (day == DM_CHATTY ? 0.5f : 1); return surprise(); }
    float lonely = min(1.0f, s.lastTouch / 900);
    enum { W_IDLE, W_LOOK, W_WANDER, W_ASK, W_MISCHIEF, W_ATTENTION, W_GROOM, W_SULK, W_NAP, W_WISE, W_COUNT };
    float w[W_COUNT] = {
        14, day == DM_DREAMY ? 14.0f : 6.0f,
        s.sick ? 0 : 6 * m.move * (0.5f + s.tr[PLAYFUL]) * s.ene / 100 * (day == DM_PLAYFUL ? 1.8f : 1),
        s.sat < 35 ? (35 - s.sat) * 3 * (1 + s.tr[GREEDY]) : 0,
        s.sick ? 0 : (1 - s.disc / 100) * (0.3f + s.tr[STUBBORN]) * (0.3f + lonely) * 7 * m.mis,
        s.tr[CUDDLY] * lonely * 10 * m.cal * (day == DM_CUDDLY ? 1.8f : 1),
        s.cle < 60 ? 5.0f : 1.0f,
        s.moo < 42 ? (42 - s.moo) * 0.5f * (0.5f + s.tr[STUBBORN]) : 0,
        s.ene < 40 ? (40 - s.ene) * 0.5f : 0,
        stage() == S_ELDER ? 3.0f : 0.0f,
    };
    float total = 0;
    for (float v : w) total += v;
    float r = rnd() * total;
    int choice = W_IDLE;
    for (int k = 0; k < W_COUNT; k++) if ((r -= w[k]) <= 0) { choice = k; break; }
    switch (choice) {
      case W_LOOK: return phase(A_LOOK, 3);
      case W_WANDER: return phase(x > 20 || (x > -20 && rnd() < 0.5f) ? A_RUNL : A_RUNR, rnd(1, 2.2f));
      case W_ASK:
        return phase(A_ASK, 3, s.tr[GREEDY] > 0.6f ? PICK("J'ai FAIM !", "À table !!", "Mon ventre gargouille !")
                                                     : PICK("J'ai un petit creux.", "On mange quand ?"));
      case W_MISCHIEF: {
        if (company) return phase(A_LOOK, 3);
        deed(D_BAD);
        Mark *oldest = &marks[0];
        for (Mark &mk : marks) if (mk.t < oldest->t) oldest = &mk;
        *oldest = {x + rnd(40, 70), 600};
        if (rnd() < 0.4f) cleanT = rnd(6, 25);
        return phase(A_FIRE, 2.2f, PICK("Hé hé hé.", "Fwoosh !", "Regarde ça !"));
      }
      case W_ATTENTION: return phase(A_ATTENTION, 2.8f, PICK("Un câlin ?", "Coucou, je suis là !", "Miaou ?"));
      case W_GROOM: s.cle = clampf(s.cle + 6); deed(D_GOOD); return phase(A_GROOM, 3, "*fait sa toilette*");
      case W_SULK: return phase(A_SULK, 3, PICK("Hmpf.", "Je boude. Un peu.", "Pff."));
      case W_NAP: napping = true; return phase(A_SLEEP, 6);
      case W_WISE: return phase(A_LOOK, 3, PICK("Prends ton temps.", "Tu as bien travaillé.", "Une chose à la fois.", "Je suis fier de toi."));
      default: return phase(A_IDLE, rnd(2, 5));
    }
  }

  void surprise(bool family = false) {
    Stage st = stage();
    enum { U_GIFT, U_STAR, U_VISITOR, U_ZOOM, U_HIC, U_DANCE, U_WEATHER, U_WORD, U_FLY, U_WINGS, U_SING, U_BOO, U_VISIT, U_IANSA, U_COUNT };
    float w[U_COUNT] = {5, 3, 5, 4, 4, 4, 3, 8, 3, 1, 4, 2, 7, 11};
    switch (s.quirk) {
      case Q_COLLECT: w[U_GIFT] *= 3; break;
      case Q_SINGER: w[U_SING] *= 3; break;
      case Q_DANCER: w[U_DANCE] *= 3; break;
      case Q_DREAMER: w[U_STAR] *= 3; w[U_WEATHER] *= 3; break;
      default: w[U_BOO] *= 3; w[U_HIC] *= 3;
    }
    if (st == S_ELDER) { w[U_ZOOM] = w[U_FLY] = 0; w[U_WORD] *= 2; }
    if (st == S_BABY) { w[U_ZOOM] *= 2; w[U_FLY] *= 2; }
    float total = 0;
    for (float v : w) total += v;
    float r = rnd() * total;
    int u = U_WORD;
    for (int k = 0; k < U_COUNT; k++) if ((r -= w[k]) <= 0) { u = k; break; }
    if (family) u = random(5) < 3 ? U_IANSA : U_VISIT;
    if (u == U_IANSA || u == U_VISIT) { visT = rnd(600, 1200); sinceVis = 0; }
    qn = 0;
    switch (u) {
      case U_GIFT:
        s.gifts++; s.bond = clampf(s.bond + 1); dirty = true;
        show(EV_GIFT, 4.5f, random(5));
        return phase(A_ATTENTION, 4, PICK("J'ai trouvé ça pour toi !", "Cadeau ! C'est pour toi.", "Regarde ce que j'ai déniché !", "Tiens, pour ta collection."));
      case U_STAR:
        show(EV_STAR, 2.4f);
        return phase(A_LOOK, 3.2f, PICK("Une étoile filante ! Fais un vœu.", "Oh ! Tu as vu ça ?"));
      case U_VISITOR:
        show(EV_VISITOR, 5.5f, random(2));
        return phase(A_LOOK, 5.5f, PICK("Oh ! De la visite.", "Chut… regarde.", "Bonjour, toi !"));
      case U_ZOOM:
        phase(A_RUNR, 0.8f, PICK("Zoomies !!", "VROUM !", "Attrape-moi !"));
        then(A_RUNL, 1.4f); then(A_RUNR, 1.4f); then(A_RUNL, 1.4f); then(A_RUNR, 0.7f); then(A_HAPPY, 1.3f, "Ouf !");
        return;
      case U_HIC:
        phase(A_FIRE, 0.45f, "Hic !");
        then(A_IDLE, 0.7f); then(A_FIRE, 0.45f, "Hic !"); then(A_IDLE, 0.6f); then(A_FIRE, 0.45f, "HIC !"); then(A_LOOK, 2, "…pardon. Le hoquet.");
        return;
      case U_DANCE:
        show(EV_NOTES, 6);
        phase(A_HAPPY, 0.84f, PICK("Je danse !", "Regarde ma danse !", "Un, deux, trois…"));
        then(A_RUNL, 0.45f); then(A_RUNR, 0.9f); then(A_RUNL, 0.45f); then(A_HAPPY, 0.84f); then(A_RUNR, 0.45f); then(A_RUNL, 0.45f); then(A_HAPPY, 1.2f, "Tadaa !");
        return;
      case U_WEATHER: {
        bool snow = random(2);
        show(snow ? EV_SNOW : EV_PETALS, 45);
        return phase(A_LOOK, 3.2f, snow ? "Oh, il neige !" : "Des pétales ! D'où ça vient ?");
      }
      case U_FLY:
        phase(A_HAPPY, 0.84f, "Je vole !");
        then(A_HAPPY, 0.84f); then(A_HAPPY, 0.84f, "Je VOLE !"); then(A_LOOK, 2.2f, "…presque.");
        return;
      case U_WINGS:
        tint = 1 + random(5);
        show(EV_CONFETTI, 4);
        return phase(A_HAPPY, 2.6f, PICK("Regarde mes ailes !", "Nouvelle couleur ! Tu aimes ?"));
      case U_SING:
        show(EV_NOTES, 5.5f);
        return phase(A_PURR, 5.5f, PICK("La la laaa…", "Mrrr mrrr miaaa…", "♥ Tralala ♥"));
      case U_BOO:
        phase(A_SLEEP, 2.6f);
        then(A_HAPPY, 1.8f, PICK("Bouh ! Je t'ai eu !", "Je dormais pas ! Hi hi."));
        return;
      case U_IANSA:
        wantVisit = iNew ? V_ISTORM : (Visit)random(V_IPASS, V_ISTORM);
        return phase(A_LOOK, 1.5f, PICK("Tiens, un courant d'air…", "Iansã ?", "Ça sent l'orage !"));
      case U_VISIT:
        wantVisit = (Visit)random(V_HELLO, V_STORY);
        return phase(A_LOOK, 1.5f, PICK("Oh ? Quelqu'un arrive !", "J'entends des pas…", "Tiens tiens…"));
      default:
        return phase(rnd() < 0.5f ? A_ATTENTION : A_LOOK, 3.2f, PICK(
            "Tu sais quoi ? Tu assures.", "J'aime bien être ici avec toi.", "Aujourd'hui, ça va bien se passer.",
            "Un pas après l'autre, ça avance.", "Je garde ton bureau. Tout va bien.", "Tu as bu de l'eau ?",
            "Les dragons aussi font des pauses.", "Le saviez-vous ? Je ronronne en do.", "J'ai compté : tu es super.",
            "Pense à sourire, ça chatouille.", "Je crois que j'ai vu une souris. Non.", "Si j'étais grand, je te porterais.",
            "On forme une belle équipe.", "Mes cornes poussent, tu trouves ?", "Devine à quoi je pense. Au poisson.",
            "Tes épaules ! Relâche-les.", "Chaque bug a peur de nous deux.", "Ilun, ça veut dire la nuit. Douce nuit."));
    }
  }
  void special(bool rare) {
    qn = 0;
    if (rare) switch (random(5)) {
      case 0: show(EV_STARS, 25); return phase(A_LOOK, 4, "Une pluie d'étoiles ! Regarde !");
      case 1: rainbow = 45; show(EV_CONFETTI, 6); return phase(A_HAPPY, 3, "Mes ailes ! Toutes les couleurs !");
      case 2: wantVisit = V_ITEMPEST; return phase(A_LOOK, 1.5f, "Le ciel gronde… Iansã !");
      default: wantVisit = (Visit)random(V_LEAVES, V_FAMILY + 1); return phase(A_LOOK, 1.5f, "Oh ! Ça, c'est rare…");
    }
    if (random(6) == 0) { s.moo = clampf(s.moo + 15); show(EV_HEARTS, 8); return phase(A_HAPPY, 3, "Quelle belle journée !"); }
    wantVisit = random(3) == 0 ? (Visit)random(V_ISTORM, V_ITEMPEST) : (Visit)random(V_STORY, V_LEAVES);
    phase(A_LOOK, 1.5f, PICK("Oh ? Quelqu'un arrive !", "Je reconnais ces pas !"));
  }
  void milestones() {
    static const uint8_t BOND[4] = {25, 50, 75, 100};
    static const uint16_t HOURS[9] = {10, 50, 100, 250, 500, 1000, 2000, 4000, 8000};
    if (s.bondMiles < 4 && s.bond >= BOND[s.bondMiles]) {
      static const char *const TXT[4] = {"On devient amis, non ?", "Tu es mon humain préféré.", "Je te suivrais partout.", "Toi et moi, pour toujours ♥"};
      show(EV_HEARTS, 6); go(A_HAPPY, 3, TXT[s.bondMiles++]); dirty = true;
    } else if (s.hourMiles < 9 && s.total / 3600 >= HOURS[s.hourMiles]) {
      char line[48];
      snprintf(line, sizeof(line), tx("Déjà %u heures ensemble !"), HOURS[s.hourMiles++]);
      show(EV_CONFETTI, 5); go(A_HAPPY, 3, line); dirty = true;
    }
  }

  bool touched() {
    bool back = s.lastTouch > 7200 && act != A_SLEEP && !busy();
    s.lastTouch = 0; dirty = true;
    if (back) { s.moo = clampf(s.moo + 6); s.bond = clampf(s.bond + 1); go(A_HAPPY, 2.4f, PICK("Te revoilà ! ♥", "Tu m'as manqué !", "Enfin toi !")); }
    return back;
  }
  void poke() {
    if (touched()) return;
    if (act == A_SLEEP) return say("Zzz…", 1.5f);
    go(A_LOOK, 2, PICK("Mrrp ?", "Oui ?", "Coucou !"));
  }
  void pet() {
    if (touched()) return;
    if (act == A_SLEEP) return say("rrr… rrr…", 1.5f);
    if (act == A_SULK && rnd() < s.tr[STUBBORN] * (1 - s.bond / 130)) return say("Hmpf. Bon… encore.", 1.5f);
    pets += 1;
    if (pets > 4 + 6 * s.tr[CUDDLY]) return go(A_LOOK, 2.2f, "Hi hi, ça chatouille !");
    s.moo = clampf(s.moo + 4 * (0.5f + s.tr[CUDDLY])); s.bond = clampf(s.bond + 0.6f);
    go(A_PURR, 2.6f, PICK("Rrrrrr…", "Encore…", "♥"));
  }
  void feed(Food f) {
    float like = s.likes[f];
    touched();
    if (act == A_SLEEP) return say("Zzz…", 1.5f);
    if (s.sick == K_TUMMY) return go(A_IDLE, 2.2f, "Plus tard, mon ventre…");
    if (s.sat > 90) {
      if ((s.stuffed += 1) >= 3) return sicken(K_TUMMY);
      return go(A_IDLE, 2, "Plus faim, merci !");
    }
    if (like < -0.3f && rnd() * 100 > s.disc) { deed(D_BAD); return go(A_SULK, 2.6f, "Beurk ! Pas ça."); }
    if (s.sat > 60) learn(GREEDY, 0.02f);
    s.sat = clampf(s.sat + FOOD_SAT[f]); s.moo = clampf(s.moo + like * 8); s.bond = clampf(s.bond + 0.4f);
    food = f;
    if (like < -0.3f) deed(D_GOOD);
    go(A_EAT, 2.4f, like > 0.5f ? "Miam !" : like < -0.3f ? "Bon… d'accord." : "Merci !");
    if (f == CHILI) then(A_FIRE, 1.6f, "Fwoosh !");
  }
  bool canPlay() {
    touched();
    if (busy()) return false;
    if (act == A_SLEEP) { say("Zzz…", 1.5f); return false; }
    if (s.ene < 20) { go(A_IDLE, 2, "Après ma sieste ?"); return false; }
    return true;
  }
  void played(int score) {
    s.moo = clampf(s.moo + 5 + score * 2); s.ene = clampf(s.ene - 8); s.bond = clampf(s.bond + 1 + score * 0.3f);
    learn(PLAYFUL, 0.015f);
    if (dGames < 3) { dGames++; earn(lroundf(constrain(5 + score * 2, 5, 20) * (has(I_TOY) ? 1.1f : 1))); }
    go(A_HAPPY, 2, score >= 6 ? "Trop fort !!" : score >= 3 ? "Encore !" : "C'était chouette !");
  }
  void breathed() { if (dBreath < 2) { dBreath++; earn(has(I_TOY) ? 17 : 15); } s.moo = clampf(s.moo + 6); s.bond = clampf(s.bond + 1); desk = 0; go(A_PURR, 3, "On est bien, là."); }
  void wash() {
    float scared = s.tr[FEARFUL];
    touched();
    s.cle = 100; s.moo = clampf(s.moo + 3 - 6 * scared); deed(D_GOOD);
    go(scared > 0.6f ? A_LOOK : A_PURR, 2.6f, scared > 0.6f ? "Brrr ! Mais tout propre." : "Tout propre !");
  }
  void tea() {
    touched();
    if (act == A_SLEEP) return say("Zzz…", 1.5f);
    food = TEA;
    if (!s.sick) { s.moo = clampf(s.moo + 1); return go(A_EAT, 2.4f, "Mmh, c'est chaud."); }
    s.sick = K_NONE; s.bond = clampf(s.bond + 2); s.moo = clampf(s.moo + 6);
    go(A_EAT, 2.4f, "Merci, ça va mieux ! ♥");
  }
  void praise() {
    Deed recent = deedT < 12 ? lastDeed : D_NONE;
    touched(); lastDeed = D_NONE;
    if (act == A_SLEEP) return say("Zzz…", 1.5f);
    if (recent == D_GOOD) { school(4); s.bond = clampf(s.bond + 1); s.moo = clampf(s.moo + 4); return go(A_HAPPY, 2, "Je suis sage !"); }
    if (recent == D_BAD) { school(-5); learn(STUBBORN, 0.02f); return go(A_HAPPY, 2, "Hi hi, ça marche !"); }
    s.moo = clampf(s.moo + 1); go(A_PURR, 1.8f, "Merci ♥");
  }
  void scold() {
    Deed recent = deedT < 12 ? lastDeed : D_NONE;
    touched(); lastDeed = D_NONE;
    if (act == A_SLEEP) return say("Zzz…", 1.5f);
    if (recent == D_BAD) {
      school(6); learn(STUBBORN, -0.01f);
      bool stubborn = s.tr[STUBBORN] > 0.6f;
      return go(stubborn ? A_SULK : A_FAIL, 2.2f, stubborn ? "Pff… d'accord." : "Oups, pardon !");
    }
    go(A_LOOK, 2.2f, "Hein ? Moi ?");
  }
  void lights() {
    s.lightsOff = !s.lightsOff; touched();
    if (s.lightsOff) go(A_SLEEP, 6, s.ene > 80 && s.tr[STUBBORN] > 0.5f ? "Déjà ? Bon…" : "Bonne nuit !");
    else if (!busy()) actT = 0;
  }
  void claudeEvent(Claude c) {
    Claude was = claude;
    claude = c;
    if (act == A_SLEEP || c == was) return;
    if (c == C_ERROR) go(A_LOOK, 2.6f, PICK("Pas grave, on va trouver !", "Ça arrive. On réessaie ?"));
    if (c == C_NONE && was == C_WORKING && dClaude < 120) { dClaude += 8; earn(8); }
    if (c == C_NONE && was == C_WORKING) go(A_HAPPY, 2.2f, PICK("Bien joué !", "Et voilà le travail !"));
  }

  int describe(const char *words[6]) {
    static const char *const HI[TRAIT_COUNT] = {"gourmand", "joueur", "câlin", "têtu", "prudent"};
    static const char *const LO[TRAIT_COUNT] = {"petit appétit", "calme", "indépendant", "docile", "téméraire"};
    int n = 0;
    for (int k = 0; k < TRAIT_COUNT; k++) {
      if (s.tr[k] > 0.65f) words[n++] = HI[k];
      else if (s.tr[k] < 0.3f) words[n++] = LO[k];
    }
    if (s.disc > 70) words[n++] = "bien élevé";
    else if (s.disc < 30) words[n++] = "espiègle";
    if (n == 0) words[n++] = "équilibré";
    return n;
  }
};
