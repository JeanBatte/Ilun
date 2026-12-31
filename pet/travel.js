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
  return { tidy, pretty, leave, recall, check, arrive, finish, ready: !!(window.crypto && crypto.subtle) };
})();
