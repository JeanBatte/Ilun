const Travel = (() => {
  const LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789", SEEN = "ilun-trips";
  const bytes = n => crypto.getRandomValues(new Uint8Array(n));
  const hex = b => [...new Uint8Array(b)].map(x => x.toString(16).padStart(2, "0")).join("");
  const utf = t => new TextEncoder().encode(t);
  const tidy = v => String(v || "").toUpperCase().replace(/[^A-Z0-9]/g, "").slice(0, 12);
  const pretty = code => code.replace(/(.{4})(?=.)/g, "$1 ");
  const b64 = b => { let s = ""; for (const x of new Uint8Array(b)) s += String.fromCharCode(x); return btoa(s); };
  const raw = t => Uint8Array.from(atob(t), c => c.charCodeAt(0));
  const seen = () => { try { return JSON.parse(localStorage.getItem(SEEN)) || {}; } catch (e) { return {}; } };
  const remember = d => localStorage.setItem(SEEN, JSON.stringify(d));
  async function keys(code) {
    const base = await crypto.subtle.importKey("raw", utf(code), "PBKDF2", false, ["deriveBits"]);
    const bits = new Uint8Array(await crypto.subtle.deriveBits({ name: "PBKDF2", hash: "SHA-256", salt: utf("ilun-trip"), iterations: 150000 }, base, 384));
    return { id: hex(bits.slice(0, 16)), key: await crypto.subtle.importKey("raw", bits.slice(16), "AES-GCM", false, ["encrypt", "decrypt"]) };
  }
  async function seal(key, data) {
    const iv = bytes(12);
    return b64(iv) + "." + b64(await crypto.subtle.encrypt({ name: "AES-GCM", iv }, key, utf(JSON.stringify(data))));
  }
  async function unseal(key, box) {
    const [iv, body] = box.split(".");
    return JSON.parse(new TextDecoder().decode(await crypto.subtle.decrypt({ name: "AES-GCM", iv: raw(iv) }, key, raw(body))));
  }
  async function ask(id, action, body) {
    let r;
    try { r = await fetch(`${Friends.relay}/trip/${id}${action ? "/" + action : ""}`, body ? { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) } : {}); }
    catch (e) { throw new Error("net"); }
    const data = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(data.error || "net");
    return data;
  }
  function forget(c) {
    Companions.remove(c.id);
    Friends.forget(c.id);
  }
  function settle(c) {
    c.place = "app"; delete c.trip;
    Companions.save(c);
  }
  async function leave(c) {
    const code = [...bytes(12)].map(b => LETTERS[b & 31]).join(""), who = hex(bytes(16)), { id, key } = await keys(code), friend = Friends.pass(c.id);
    const box = await seal(key, { v: 1, id: c.id, character: c.character, decor: c.decor, life: Companions.life(c.id), friend: friend ? { code: friend.code, key: friend.key } : null });
    await ask(id, "leave", { box });
    c.place = "away"; c.trip = { code, who };
    Companions.save(c);
    return code;
  }
  async function recall(c) {
    const { id } = await keys(c.trip.code), r = await ask(id, "take", { who: c.trip.who });
    if (r.state === "gone") { forget(c); return "gone"; }
    if (r.state === "taken") await ask(id, "done", { who: c.trip.who });
    settle(c);
    return "back";
  }
  async function check(c) {
    const { id } = await keys(c.trip.code), r = await ask(id);
    return r.state === "waiting" ? "waiting" : recall(c);
  }
  async function finish() {
    const d = seen();
    for (const [id, t] of Object.entries(d)) {
      if (!t.got) continue;
      try { await ask(id, "done", { who: t.who }); delete d[id]; remember(d); } catch (e) {}
    }
  }
  async function arrive(input) {
    const code = tidy(input);
    if (code.length !== 12) throw new Error("code");
    const mine = Companions.all().find(c => c.trip && c.trip.code === code);
    if (mine) { if (await recall(mine) === "gone") throw new Error("gone"); return Companions.find(mine.id); }
    const { id, key } = await keys(code), d = seen(), t = d[id] || { who: hex(bytes(16)) };
    if (t.got) { await finish(); return Companions.find(t.got); }
    d[id] = t; remember(d);
    const r = await ask(id, "take", { who: t.who });
    if (r.state !== "taken") { delete d[id]; remember(d); throw new Error(r.state === "gone" ? "gone" : "unknown"); }
    let box;
    try { box = await unseal(key, r.box); } catch (e) { throw new Error("unknown"); }
    const c = Companions.adopt(box);
    if (box.friend) Friends.keep(c.id, box.friend, c.character.name);
    t.got = c.id; d[id] = t; remember(d);
    await finish();
    return c;
  }
  const HOLD = "ilun-card-trip", BAG = "ilun-card-bag";
  const TRAITS = ["greedy", "playful", "cuddly", "stubborn", "fearful"], FOODS = ["fish", "chili", "broccoli"], SICK = [null, "cold", "tummy"];
  const stored = key => { try { return JSON.parse(localStorage.getItem(key)); } catch (e) { return null; } };
  const unhex = text => Uint8Array.from(text.match(/../g) || [], h => parseInt(h, 16));
  async function card(host, path, k, args) {
    const url = `http://${host}${path}?${new URLSearchParams({ k, ...(args || {}) })}`, method = args ? "POST" : "GET";
    const http = window.Capacitor && Capacitor.isNativePlatform && Capacitor.isNativePlatform() && Capacitor.Plugins && Capacitor.Plugins.CapacitorHttp;
    let status, data;
    try {
      if (http) {
        const r = await http.request({ method, url, connectTimeout: 6000, readTimeout: 9000 });
        status = r.status; data = typeof r.data === "string" ? JSON.parse(r.data || "{}") : r.data || {};
      } else {
        const stop = new AbortController(), timer = setTimeout(() => stop.abort(), 9000);
        const r = await fetch(url, { method, signal: stop.signal });
        clearTimeout(timer);
        status = r.status; data = await r.json().catch(() => ({}));
      }
    } catch (e) { throw new Error("card"); }
    if (status !== 200) throw new Error({ key: "cardkey", slow: "cardslow", away: "cardaway", home: "cardfull", busy: "cardbusy", pet: "cardpet" }[data.error] || "card");
    return data;
  }
  function unpack(text, zoo) {
    const v = new DataView(unhex(text).buffer), f = o => v.getFloat32(o, true);
    if (v.byteLength !== 116 || v.getUint8(0) !== 5) throw new Error("cardpet");
    const mask = v.getUint8(114);
    return { v: 3, age: f(4), sat: f(12), ene: f(16), moo: f(20), cle: f(24), bond: f(28), disc: f(32),
      traits: Object.fromEntries(TRAITS.map((key, i) => [key, f(36 + i * 4)])), likes: Object.fromEntries(FOODS.map((key, i) => [key, f(56 + i * 4)])),
      lastTouch: f(68), sickH: f(72), neglect: f(76), stuffed: f(80), life: v.getUint16(96, true), lightsOff: !!v.getUint8(100), sick: SICK[v.getUint8(101)] || null,
      embers: v.getUint32(108, true), items: v.getUint16(112, true), rooms: [0, 1, 2, 3, 4, 5, 6, 7].filter(r => mask >> r & 1), room: v.getUint8(115), zoo: zoo >>> 0, card: text };
  }
  function pack(life) {
    const b = unhex(life.card), v = new DataView(b.buffer), num = (x, lo, hi) => Math.min(hi, Math.max(lo, Number.isFinite(+x) ? +x : lo)), put = (o, x, lo, hi) => v.setFloat32(o, num(x, lo, hi), true);
    if (b.length !== 116) throw new Error("cardpet");
    const count = num(life.life || 1, 1, 65535), grown = Math.max(0, v.getUint16(96, true) === count ? life.age - v.getFloat32(4, true) : life.age) || 0;
    put(8, v.getFloat32(8, true) + grown, 0, 4e9); put(84, v.getFloat32(84, true) + grown, 0, 4e9);
    put(4, life.age, 0, 4e9); put(12, life.sat, 0, 100); put(16, life.ene, 0, 100); put(20, life.moo, 0, 100); put(24, life.cle, 0, 100); put(28, life.bond, 0, 100); put(32, life.disc, 0, 100);
    TRAITS.forEach((key, i) => put(36 + i * 4, (life.traits || {})[key], 0, 1));
    FOODS.forEach((key, i) => put(56 + i * 4, (life.likes || {})[key], -1, 1));
    put(68, life.lastTouch, 0, 4e9); put(72, life.sickH, 0, 4e9); put(76, life.neglect, 0, 4e9); put(80, life.stuffed, 0, 4e9);
    v.setUint16(96, count, true); v.setUint8(100, life.lightsOff ? 1 : 0); v.setUint8(101, Math.max(0, SICK.indexOf(life.sick)));
    v.setUint32(108, num(life.embers, 0, 4e9), true); v.setUint16(112, num(life.items, 0, 65535), true);
    const rooms = (Array.isArray(life.rooms) ? life.rooms : [0]).filter(r => r >= 0 && r < 8), mask = rooms.reduce((m, r) => m | 1 << r, 1);
    v.setUint8(114, mask); v.setUint8(115, mask >> life.room & 1 ? life.room : 0);
    return hex(b);
  }
  async function fromCard(host, k) {
    const info = await card(host, "/trip", k);
    let hold = stored(HOLD);
    if (info.away && !(hold && hold.id === info.id)) throw new Error(Companions.home().some(c => (Companions.life(c.id) || {}).card) ? "cardhere" : "cardaway");
    if (!info.away) {
      hold = { id: hex(bytes(12)), name: info.name, figs: info.figs, life: unpack(info.pet, info.zoo) };
      localStorage.setItem(HOLD, JSON.stringify(hold));
      await card(host, "/trip/leave", k, { id: hold.id });
    }
    const character = JSON.parse(JSON.stringify(Character.DEFAULT));
    character.name = hold.name || character.name;
    (hold.figs || []).forEach((name, i) => { if (name && character.figs && character.figs[i]) character.figs[i].name = name; });
    const c = Companions.adopt({ id: "", character, decor: {}, life: hold.life }), bag = stored(BAG);
    if (bag) { Friends.keep(c.id, bag, character.name); localStorage.removeItem(BAG); }
    localStorage.removeItem(HOLD);
    return c;
  }
  async function toCard(c, host, k) {
    const life = Companions.life(c.id), pending = c.trip && c.trip.device;
    if (!life || !life.card) throw new Error("cardonly");
    const info = await card(host, "/trip", k);
    if (!info.away && !pending) throw new Error("cardfull");
    c.place = "away"; c.trip = { device: host, id: pending ? c.trip.id : hex(bytes(12)) };
    Companions.save(c);
    await card(host, "/trip/home", k, { id: c.trip.id, pet: pack(life), zoo: String((life.zoo || 0) >>> 0) });
    const friend = Friends.pass(c.id);
    if (friend) localStorage.setItem(BAG, JSON.stringify({ code: friend.code, key: friend.key }));
    forget(c);
  }
  async function stay(c, host, k) {
    const info = await card(host, "/trip", k);
    if (info.away) { settle(c); return "back"; }
    forget(c);
    return "gone";
  }
  return { fromCard, toCard, stay, tidy, pretty, leave, recall, check, arrive, finish, ready: !!(window.crypto && crypto.subtle) };
})();
