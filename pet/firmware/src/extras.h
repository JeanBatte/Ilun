const struct { uint8_t d, m; const char *line; } FEASTS[4] = {{1, 1, "Bonne année !"}, {14, 2, "Joyeuse Saint-Valentin !"}, {31, 10, "Joyeux Halloween !"}, {25, 12, "Joyeux Noël !"}};
const uint8_t MOUSE = 7, DUEL_N = 5;
int8_t testSeason = -1, testWx = -1, wxKind = WX_NONE;
uint8_t testD = 0, testM = 0, albumPage = 0, swallow = 0;
int wxTemp = 99;
uint32_t wxAt = 30000, wxSayAt = 0, partyAt = 0, touchAt = 0;
float confT = 0;
struct { uint8_t n, kind[4], arg[4]; char line[4][44], who[4][13]; } party = {};

bool today(int &d, int &m, int &y) {
  time_t sec = time(nullptr);
  if (hourNow() < 0) return false;
  struct tm t;
  localtime_r(&sec, &t);
  d = testD ? testD : t.tm_mday; m = testM ? testM : t.tm_mon + 1; y = t.tm_year + 1900;
  return true;
}
int season() {
  int d, m, y;
  if (testSeason >= 0) return testSeason;
  if (!today(d, m, y)) return -1;
  int k = (m % 12) / 3;
  return cfg.located && cfg.lat < 0 ? (k + 2) % 4 : k;
}
int8_t weather() { return testWx >= 0 ? testWx : wxKind; }
void saveCfg() { prefs.putBytes("cfg", &cfg, sizeof(cfg)); }

void keepMemo(uint8_t kind, uint8_t arg, const char *name) {
  int d = 0, m = 0, y = 0;
  today(d, m, y);
  bool yearly = kind == K_SNOW || kind == K_FEAST || kind == K_BDAY || kind == K_MINE;
  for (const Memo &e : album) if (e.kind == kind && e.arg == arg && !strncmp(e.name, name, 12) && (!yearly || e.y == y % 100) && (kind != K_GIFT || (e.d == d && e.m == m))) return;
  if (album[ALBUM_N - 1].kind) { memmove(album, album + 1, sizeof(Memo) * (ALBUM_N - 1)); album[ALBUM_N - 1] = {}; }
  for (Memo &e : album) if (!e.kind) { e.kind = kind; e.arg = arg; e.d = d; e.m = m; e.y = y % 100; strlcpy(e.name, name, sizeof(e.name)); break; }
  prefs.putBytes("album", album, sizeof(album));
}
void memoText(const Memo &e, char *out, size_t size) {
  switch (e.kind) {
    case K_SNOW: strlcpy(out, "Il a neigé !", size); break;
    case K_FEAST: strlcpy(out, FEASTS[e.arg % 4].line, size); if (char *c = strstr(out, " !")) *c = 0; break;
    case K_BDAY: snprintf(out, size, "Anniversaire : %s", e.name); break;
    case K_MINE: strlcpy(out, "Mon anniversaire", size); break;
    case K_ROOM: snprintf(out, size, "Nouvelle pièce : %s", ROOM_NAMES[e.arg % ROOM_TOTAL]); break;
    case K_ITEM: snprintf(out, size, "Achat : %s", ITEM_NAMES[e.arg % ITEM_COUNT]); break;
    case K_TREASURE: snprintf(out, size, "Trésor : %s", BUGS[e.arg % BUG_COUNT].name); break;
    case K_PAGES: if (e.arg >= BUG_COUNT) strlcpy(out, "Carnet du jardin complet !", size); else if (e.arg == 1) strlcpy(out, "Première page du carnet", size); else snprintf(out, size, "%u pages au carnet", e.arg); break;
    case K_GREW: snprintf(out, size, e.arg == S_ELDER ? "Devenu sage" : "A grandi : %s", STAGE_NAMES[e.arg]); break;
    case K_TRIP: snprintf(out, size, "Premier voyage chez %s", e.name); break;
    case K_GUEST: snprintf(out, size, "Première visite de %s", e.name); break;
    case K_GIFT: snprintf(out, size, "Cadeau reçu chez %s", e.name); break;
    case K_DUEL: snprintf(out, size, "Course à la souris avec %s", e.name); break;
    default: out[0] = 0;
  }
}
void drawAlbum() {
  int n = 0;
  for (const Memo &e : album) n += e.kind != 0;
  int pages = max(1, (n + 7) / 8);
  albumPage = min<int>(albumPage, pages - 1);
  char line[48];
  box(30, 24, 260, 176, INK, LILAC);
  text("Album", 44, 30, YELLOW, 0, 2);
  snprintf(line, sizeof(line), "%d/%d", albumPage + 1, pages); text(line, 276, 34, MUTED, 2);
  if (!n) text("Les beaux moments viendront ici.", 160, 100, MUTED, 1);
  for (int i = 0; i < 8; i++) {
    int k = n - 1 - albumPage * 8 - i;
    if (k < 0) break;
    const Memo &e = album[k];
    if (e.d) snprintf(line, sizeof(line), "%02u/%02u", e.d, e.m); else strcpy(line, "--/--");
    text(line, 38, 52 + i * 15, LILAC);
    memoText(e, line, 37); text(line, 74, 52 + i * 15, PAPER);
  }
  if (pages > 1) { box(36, 178, 26, 18, BTN, EDGE); text("<", 49, 183, PAPER, 1); box(258, 178, 26, 18, BTN, EDGE); text(">", 271, 183, PAPER, 1); }
  text("(touchez ailleurs pour fermer)", 160, 186, EDGE, 1);
}
void albumTap(int x, int y) {
  int n = 0;
  for (const Memo &e : album) n += e.kind != 0;
  int pages = (n + 7) / 8;
  if (pages > 1 && y >= 172 && y < 200 && (x < 70 || x > 250) && x >= 30 && x <= 290) { albumPage = (albumPage + (x < 70 ? pages - 1 : 1)) % pages; return; }
  menu = M_NONE;
}

uint16_t wxTint(uint16_t c) {
  int8_t k = weather();
  if (k <= WX_CLEAR) return c;
  const int to[3] = {k == WX_FOG ? 200 : 120, k == WX_FOG ? 204 : 124, k == WX_FOG ? 214 : 140}, a = k == WX_FOG ? 50 : 40;
  int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
  return rgb(r + (to[0] - r) * a / 100, g + (to[1] - g) * a / 100, b + (to[2] - b) * a / 100);
}
bool fetchWeather() {
  bool ok = false;
  if (!cfg.located) return true;
  if (wifiState != WF_ON) return false;
  WiFiClient client;
  HTTPClient http;
  char url[150];
  snprintf(url, sizeof(url), "http://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code", cfg.lat, cfg.lon);
  http.setConnectTimeout(2500); http.setTimeout(2500);
  if (http.begin(client, url) && http.GET() == 200) {
    String body = http.getString();
    int at = body.indexOf("\"current\":{"), c = at < 0 ? -1 : body.indexOf("\"weather_code\":", at), t = at < 0 ? -1 : body.indexOf("\"temperature_2m\":", at);
    if (c >= 0 && t >= 0) {
      int code = body.substring(c + 15).toInt();
      int8_t k = code <= 1 ? WX_CLEAR : code <= 3 ? WX_CLOUD : code <= 48 ? WX_FOG : code >= 95 ? WX_STORM : (code >= 71 && code <= 77) || code == 85 || code == 86 ? WX_SNOW : WX_RAIN;
      if (k != wxKind) wxSayAt = (millis() + 20000) | 1;
      wxKind = k; wxTemp = lroundf(body.substring(t + 17).toFloat()); ok = true;
    }
  }
  http.end();
  return ok;
}
void weatherSay() {
  static const char *const LINES[6][2] = {{"Il fait beau dehors !", "Quel beau ciel !"}, {"Tiens, des nuages.", "Le ciel est tout gris."}, {"On ne voit rien, dehors !", "Quel brouillard !"},
                                          {"Il pleut dehors.", "On est bien, au sec."}, {"Oh, de la neige !", "Tout est blanc dehors !"}, {"Ça gronde dehors !", "Un orage ! On reste au chaud."}};
  static char line[40];
  int8_t k = weather();
  if (testWx < 0 && wxTemp <= 2 && random(3) == 0) snprintf(line, sizeof(line), "Brr, %d° dehors !", wxTemp);
  else if (testWx < 0 && wxTemp >= 28 && wxTemp < 60 && random(3) == 0) snprintf(line, sizeof(line), "Quelle chaleur, %d° !", wxTemp);
  else strlcpy(line, LINES[k][random(2)], sizeof(line));
  pet.go(A_LOOK, 3.2f, line);
}
void drawSky(uint32_t now, const int16_t zone[12][4], uint8_t zoneN) {
  bool garden = pet.s.room == GARDEN;
  int8_t k = weather();
  int se = season();
  float T = now / 1000.0f;
  if (k >= WX_RAIN) for (int z = 0; z < zoneN; z++) {
    int x = zone[z][0], y = zone[z][1], w = zone[z][2], h = zone[z][3];
    if (w < 3 || h < 6 || y >= yo + BAND || y + h <= yo) continue;
    int n = constrain((w * h + (garden ? 700 : 100)) / (garden ? 1400 : 200), 1, 48);
    for (int i = 0; i < n; i++) {
      if (k == WX_SNOW) rect(x + (int)(i * 0.618f * w + z * 7 + sinf(T + i) * 3 + w) % w, y + (int)(T * 22 + i * 29.3f + z * 11) % (h - 1), 2, 2, TFT_WHITE);
      else { int rx = x + 2 + (int)(i * 0.618f * w + z * 7) % (w - 2), ry = y + (int)(T * 190 + i * 37.3f + z * 13) % (h - 5); rect(rx, ry, 1, 2, rgb(156, 196, 234)); rect(rx - 1, ry + 2, 1, 2, rgb(156, 196, 234)); rect(rx - 2, ry + 4, 1, 2, rgb(156, 196, 234)); }
    }
    if (k == WX_STORM && (now / 120) % 67 == 0) rect(x, y, w, h, TFT_WHITE);
  }
  if (!garden) return;
  if (se == 0 || k == WX_SNOW) { rect(0, FLOOR - 1, 320, 5, rgb(238, 242, 255)); for (int i = 0; i < 9; i++) rect(8 + i * 37, FLOOR - 3, 14 + (i * 7) % 9, 2, rgb(238, 242, 255)); }
  if (se == 3) for (int i = 0; i < 14; i++) {
    uint16_t c = i % 3 == 0 ? rgb(217, 116, 43) : i % 3 == 1 ? rgb(184, 72, 42) : rgb(201, 160, 58);
    if (i < 8) rect((int)(i * 71 + sinf(T * 0.8f + i) * 14 + 320) % 320, 20 + (int)(T * 14 + i * 47) % (FLOOR - 22), 3, 2, c);
    else rect(14 + (i - 8) * 53, FLOOR + 1 - i % 2, 4, 2, c);
  }
  if (se == 1) for (int i = 0; i < 13; i++) {
    if (i < 6) rect((int)(i * 83 + sinf(T * 0.6f + i) * 18 + 320) % 320, 20 + (int)(T * 9 + i * 61) % (FLOOR - 22), 2, 2, rgb(255, 196, 220));
    else { rect(21 + (i - 6) * 44, FLOOR - 2, 1, 4, rgb(79, 154, 85)); rect(20 + (i - 6) * 44, FLOOR - 4, 3, 3, i % 2 ? PINK : YELLOW); }
  }
  if (se == 2 && nightAmt(hourNow()) > 0.5f) for (int i = 0; i < 6; i++) if (sinf(T * 1.7f + i * 2.1f) > 0.2f) rect(30 + (int)(i * 57 + sinf(T * 0.4f + i) * 20) % 260, 70 + (i * 37) % 90 + (int)(cosf(T * 0.5f + i) * 8), 2, 2, rgb(246, 255, 138));
}

const uint16_t RAINBOW[6] = {rgb(255, 90, 90), rgb(255, 176, 60), rgb(255, 224, 102), rgb(123, 224, 138), rgb(126, 200, 255), rgb(201, 160, 255)};
void partyScan() {
  int d, m, y;
  uint8_t was = party.n;
  party.n = 0;
  if (!today(d, m, y)) return;
  if (!cfg.born[0] && !testD) { cfg.born[0] = d; cfg.born[1] = m; cfg.born[2] = y % 100; saveCfg(); }
  auto add = [&](uint8_t kind, uint8_t arg, const char *who) { if (party.n < 4) { party.kind[party.n] = kind; party.arg[party.n] = arg; strlcpy(party.who[party.n], who, 13); party.n++; } return party.line[party.n - 1]; };
  for (const auto &e : cfg.dates) if (e.name[0] && e.d == d && e.m == m && party.n < 4) snprintf(add(K_BDAY, 0, e.name), 44, "Joyeux anniversaire, %s !", e.name);
  if (cfg.born[0] == d && cfg.born[1] == m && cfg.born[2] < y % 100 && party.n < 4) { int a = y % 100 - cfg.born[2]; snprintf(add(K_MINE, 0, ""), 44, "C'est mon anniversaire ! %d an%s !", a, a > 1 ? "s" : ""); }
  for (int i = 0; i < 4; i++) if (FEASTS[i].d == d && FEASTS[i].m == m && party.n < 4) strlcpy(add(K_FEAST, i, ""), FEASTS[i].line, 44);
  if (party.n && !was) partyAt = (millis() + 6000) | 1;
}
void drawParty(bool front) {
  if (!front) {
    if (party.n && yo == 0) for (int i = 0; i < 16; i++) {
      int x = 7 + i * 20, y = 20 + lroundf(sinf(i / 15.0f * PI) * 6);
      rect(x - 6, y, 20, 1, EDGE);
      rect(x, y + 1, 7, 2, RAINBOW[i % 6]); rect(x + 1, y + 3, 5, 2, RAINBOW[i % 6]); rect(x + 2, y + 5, 3, 2, RAINBOW[i % 6]); rect(x + 3, y + 7, 1, 1, RAINBOW[i % 6]);
    }
    return;
  }
  if (confT > 0) for (int i = 0; i < 26; i++) {
    float y = -50 + (i * 37) % 64 + (4.2f - confT) * (34 + (i * 7) % 42);
    if (y < FLOOR + 4) rect(16 + (i * 53) % 288 + (int)(sinf(y / 9) * 3), y, 3, 3, RAINBOW[i % 6]);
  }
}

void giveGift() {
  if (trip.memo & (1 << T_GIFT)) { pet.say("Déjà offert !", 1.6f); return; }
  if (!together(T_GIFT, 4)) return;
  int n = 0;
  trip.gift = -1;
  for (int k = 0; k < BUG_COUNT; k++) if ((zoo >> k & 1) && BUGS[k].cat != 3 && random(++n) == 0) trip.gift = k;
  pet.say("C'est pour toi !", 2.2f); pet.earn(3); addFx('h', trip.x, 110, 1.4f);
}
const char *takeGift() {
  static char line[64];
  int k = trip.gift;
  if (k < -1) return nullptr;
  trip.gift = -2;
  keepMemo(K_GIFT, 0, trip.peer);
  if (k >= 0 && k < BUG_COUNT && !(zoo >> k & 1)) { zoo |= 1UL << k; prefs.putUInt("zoo2", zoo); snprintf(line, sizeof(line), "%s m'a offert une page : %s !", trip.peer, BUGS[k].name); }
  else { pet.earn(5); snprintf(line, sizeof(line), "%s m'a offert un biscuit !", trip.peer); }
  return line;
}

void duelRound(uint8_t n, float wait) {
  if (n == 1 || !duel.on) { duel = {}; duel.on = true; }
  duel.host = visit.kind == V_FRIEND; duel.n = n; duel.wait = wait; duel.t = 0; duel.mine = duel.theirs = -1; duel.show = duel.early = duel.idle = 0;
  if (duel.host) { duelNum = wait * 1000; nowSend(N_DUEL, tripMac); }
}
void duelStart() { if (!duel.on && together(T_DUEL, 3)) duelRound(1, random(1500, 4000) / 1000.0f); }
void duelTap() {
  if (duel.mine >= 0 || duel.show > 0 || duel.idle > 0) return;
  if (duel.t < duel.wait) { duel.early = 0.7f; return; }
  duel.mine = (duel.t - duel.wait) * 1000; duelNum = duel.mine; nowSend(N_TAP, tripMac);
}
void updateDuel(float dt) {
  static char line[32];
  if (!duel.on) return;
  if (!isTrip()) { duel.on = false; return; }
  if (duel.host) trip.leave = max(trip.leave, visit.t + 8); else trip.back = max(trip.back, visit.t + 12);
  if (duel.early > 0) duel.early -= dt;
  if (duel.idle > 0) { if ((duel.idle -= dt) <= 0) duel.on = false; return; }
  if (duel.show > 0) {
    if ((duel.show -= dt) > 0) return;
    if (duel.n >= DUEL_N) {
      bool won = duel.me > duel.them;
      pet.earn(won ? 8 : 5); keepMemo(K_DUEL, 0, trip.peer);
      if (duel.host) { if (won) strcpy(line, "J'ai gagné !"); else if (duel.me == duel.them) strcpy(line, "Égalité !"); else snprintf(line, sizeof(line), "Bravo, %s !", trip.peer); pet.say(line, 2.4f); }
      duel.on = false;
    } else if (duel.host) duelRound(duel.n + 1, random(1500, 4000) / 1000.0f);
    else duel.idle = 6;
    return;
  }
  duel.t += dt;
  if (duel.mine < 0 && duel.t > duel.wait + 3) { duel.mine = 3000; duelNum = 3000; nowSend(N_TAP, tripMac); }
  if (duel.mine >= 0 && duel.theirs < 0 && duel.t > duel.wait + 8) duel.theirs = 3000;
  if (duel.mine >= 0 && duel.theirs >= 0) {
    duel.won = duel.theirs > duel.mine ? 1 : duel.theirs < duel.mine ? -1 : 0;
    if (duel.won >= 0) duel.me++;
    if (duel.won <= 0) duel.them++;
    duel.show = 1.8f;
  }
}
void drawDuel() {
  char line[48];
  bool go = duel.t >= duel.wait;
  box(50, 58, 220, 112, INK, YELLOW);
  text("Course à la souris", 160, 66, YELLOW, 1);
  snprintf(line, sizeof(line), "%s %u  -  %u %s", myName, duel.me, duel.them, trip.peer); text(line, 160, 84, PAPER, 1);
  snprintf(line, sizeof(line), "Manche %u/%u", duel.n, DUEL_N); text(line, 160, 156, MUTED, 1);
  if (duel.show > 0) {
    if (duel.won > 0) snprintf(line, sizeof(line), "Gagné ! %ld ms", (long)duel.mine); else if (duel.won < 0) snprintf(line, sizeof(line), "%s a été plus rapide !", trip.peer); else strcpy(line, "Égalité !");
    text(line, 160, 116, GREEN, 1);
  } else if (duel.idle > 0) text("...", 160, 116, MUTED, 1);
  else if (go && duel.mine < 0) { drawBugAt(MOUSE, 146, 100, 4, false); text("Touchez !", 160, 138, YELLOW, 1); }
  else if (go) { snprintf(line, sizeof(line), "On attend %s...", trip.peer); text(line, 160, 116, MUTED, 1); }
  else text(duel.early > 0 ? "Pas encore !" : "Prêt... attendez la souris", 160, 116, MUTED, 1);
}

void cfgPage() {
  if (wifiState == WF_SETUP) return wifiPage();
  String h = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Ilun</title>"
               "<style>body{font:17px system-ui;background:#1c1a26;color:#efeaff;max-width:24em;margin:2em auto;padding:0 1em}"
               "input,button{font:inherit;width:100%;box-sizing:border-box;padding:.6em;margin:.3em 0 1em;border-radius:8px;border:1px solid #544c73;background:#262233;color:#efeaff}"
               "button{background:#7a4fe0;border:0;font-weight:600}h1{color:#ffe066}h2{font-size:1em;color:#c9b3ff}.r{display:flex;gap:.4em}.r input{margin-bottom:.4em}.r input+input{width:5em}small{color:#a79fc6}</style>"
               "<h1>Ilun</h1><form method=post action=/set><label>Nom du compagnon<input name=n maxlength=11 value=\"");
  h += htmlSafe(myName);
  h += F("\"></label><h2>La famille</h2><div class=r>");
  for (int i = 0; i < 2; i++) { h += "<input name=f"; h += i; h += " maxlength=12 value=\""; h += htmlSafe(cfg.figs[i]); h += "\" style='width:100%'>"; }
  h += F("</div><h2>Météo</h2><label>Ville<input name=c maxlength=23 value=\"");
  h += htmlSafe(cfg.located ? cfg.city : "");
  h += F("\"></label><small>La ville sert uniquement à demander le temps qu'il fait à open-meteo.com.</small><input type=hidden name=la value=\"");
  if (cfg.located) h += String(cfg.lat, 2);
  h += F("\"><input type=hidden name=lo value=\"");
  if (cfg.located) h += String(cfg.lon, 2);
  h += F("\"><h2>Nuit</h2><label><input type=checkbox name=v style='width:auto'");
  if (cfg.veil) h += " checked";
  h += F("> Mode veilleuse</label><h2>Anniversaires (prénom, jour, mois)</h2>");
  for (int i = 0; i < 6; i++) {
    const auto &e = cfg.dates[i];
    h += "<div class=r><input name=dn"; h += i; h += " maxlength=12 value=\""; h += htmlSafe(e.name); h += "\"><input name=dd"; h += i; h += " type=number min=1 max=31 value=\"";
    if (e.name[0]) h += e.d;
    h += "\"><input name=dm"; h += i; h += " type=number min=1 max=12 value=\"";
    if (e.name[0]) h += e.m;
    h += "\"></div>";
  }
  h += F("<p><button>Enregistrer</button></form><script>f=document.forms[0];f.onsubmit=async e=>{if(f.c.value==f.c.defaultValue)return;e.preventDefault();f.la.value=f.lo.value='';"
         "try{if(f.c.value.trim()){let r=(await(await fetch('https://geocoding-api.open-meteo.com/v1/search?count=1&language=fr&name='+encodeURIComponent(f.c.value))).json()).results;"
         "if(r&&r[0]){f.c.value=r[0].name;f.la.value=r[0].latitude.toFixed(2);f.lo.value=r[0].longitude.toFixed(2)}else{alert('Ville introuvable');return}}}"
         "catch(x){alert('Pas de réseau pour chercher la ville');return}f.submit()}</script>");
  wifiWeb.send(200, "text/html", h);
}
void cfgSave() {
  if (wifiState == WF_SETUP) { wifiWeb.send(404, "text/plain", ""); return; }
  String v = wifiWeb.arg("n"); v.trim();
  if (v.length()) { strlcpy(myName, v.c_str(), sizeof(myName)); prefs.putString("name", myName); }
  for (int i = 0; i < 2; i++) { v = wifiWeb.arg(i ? "f1" : "f0"); v.trim(); strlcpy(cfg.figs[i], v.c_str(), 13); }
  v = wifiWeb.arg("c"); v.trim();
  cfg.located = v.length() && wifiWeb.arg("la").length() && wifiWeb.arg("lo").length();
  strlcpy(cfg.city, v.c_str(), sizeof(cfg.city)); cfg.lat = wifiWeb.arg("la").toFloat(); cfg.lon = wifiWeb.arg("lo").toFloat();
  if (!cfg.located) wxKind = WX_NONE;
  cfg.veil = wifiWeb.hasArg("v");
  for (int i = 0; i < 6; i++) {
    char key[5] = {'d', 'n', (char)('0' + i), 0, 0};
    v = wifiWeb.arg(key); v.trim();
    key[1] = 'd'; int d = wifiWeb.arg(key).toInt();
    key[1] = 'm'; int m = wifiWeb.arg(key).toInt();
    bool ok = v.length() && d >= 1 && d <= 31 && m >= 1 && m <= 12;
    strlcpy(cfg.dates[i].name, ok ? v.c_str() : "", 13); cfg.dates[i].d = ok ? d : 0; cfg.dates[i].m = ok ? m : 0;
  }
  saveCfg(); wxAt = (millis() + 1500) | 1;
  wifiWeb.sendHeader("Location", "/"); wifiWeb.send(303, "text/plain", "");
}

bool extrasLine(const char *line, Print &out) {
  if (!strncmp(line, "WX ", 3)) { testWx = atoi(line + 3); wxSayAt = (millis() + 3000) | 1; }
  else if (!strncmp(line, "SEASON ", 7)) testSeason = atoi(line + 7);
  else if (!strncmp(line, "DATE ", 5)) { testD = atoi(line + 5); const char *sp = strchr(line + 5, ' '); testM = sp ? atoi(sp + 1) : 0; if (!testM) testD = 0; }
  else if (!strcmp(line, "WX")) { out.print(wxKind); out.print(' '); out.println(wxTemp); return true; }
  else return false;
  out.println("OK");
  return true;
}
void extrasSetup() {
  if (prefs.getBytesLength("cfg") == sizeof(cfg)) prefs.getBytes("cfg", &cfg, sizeof(cfg));
  else { strcpy(cfg.figs[0], "Marine"); strcpy(cfg.figs[1], "Ondine"); }
  if (prefs.getBytesLength("album") == sizeof(album)) prefs.getBytes("album", album, sizeof(album));
  wifiWeb.on("/", HTTP_GET, cfgPage);
  wifiWeb.on("/set", HTTP_POST, cfgSave);
}
void extrasLoop(uint32_t now, float dt) {
  static uint32_t tick = 0;
  static uint8_t stageWas = 255;
  static bool veilWas = false;
  if (now - tick >= 1000) {
    static const float SUN[4][2] = {{8.5f, 16.5f}, {7.5f, 18.5f}, {6.5f, 20.5f}, {8, 17.5f}};
    tick = now;
    int se = season();
    sunUp = se < 0 ? 8 : SUN[se][0]; sunDown = se < 0 ? 17 : SUN[se][1];
    partyScan();
    if (weather() == WX_SNOW) keepMemo(K_SNOW, 0, "");
    uint8_t st = pet.stage();
    if (stageWas != 255 && st > stageWas) keepMemo(K_GREW, st, "");
    stageWas = st;
  }
  if (confT > 0) confT -= dt;
  if ((int32_t)(now - wxAt) >= 0 && visit.kind == V_NONE && game.type == G_NONE && menu == M_NONE) wxAt = now + (fetchWeather() ? 1800000 : 60000);
  if (weather() >= 0 && wxSayAt && (int32_t)(now - wxSayAt) >= 0 && calm()) { wxSayAt = (now + random(2400000, 4800000)) | 1; weatherSay(); }
  if (party.n && partyAt && (int32_t)(now - partyAt) >= 0 && calm()) {
    int i = random(party.n);
    partyAt = (now + random(1500000, 3000000)) | 1;
    keepMemo(party.kind[i], party.arg[i], party.who[i]);
    pet.go(A_HAPPY, 3.4f, party.line[i]); confT = 4.2f;
  }
  updateDuel(dt);
  if (finger.down) touchAt = now;
  bool dark = pet.s.lightsOff || roomDark || nightAmt(hourNow()) >= 1;
  veilOn = cfg.veil && !screenOff && dark && now - touchAt > 20000 && menu == M_NONE && game.type == G_NONE && visit.kind == V_NONE;
  if (veilWas && !veilOn && finger.down) swallow = 30;
  else if (swallow && !finger.down) swallow--;
  veilWas = veilOn;
}
