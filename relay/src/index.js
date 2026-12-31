import { DurableObject } from "cloudflare:workers";
import { imagine, validPhoto, MAX_PHOTO, MAX_PROMPT } from "./imagine.js";

const LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
const KINDS = new Set(["hello", "ask", "yes", "no", "back", "bye", "duel", "tap"]);
const STAGES = ["baby", "young", "adult", "elder"];
const FIELDS = ["t", "look", "room", "memo", "gift", "n", "wait", "ms"];
const TRIP_DAYS = 30, MAX_BOX = 250000;
const IDEAS_EACH = 30, IDEAS_ALL = 120;
const MAX_FRIENDS = 20, MAX_CARDS = 20, CARD_DAYS = 7, IDLE_DAYS = 180, DAY = 86400000;
const CORS = { "Access-Control-Allow-Origin": "*", "Access-Control-Allow-Methods": "GET,POST,DELETE,OPTIONS", "Access-Control-Allow-Headers": "Authorization,Content-Type", "Access-Control-Max-Age": "86400" };

const json = (data, status = 200) => new Response(JSON.stringify(data), { status, headers: { "Content-Type": "application/json", ...CORS } });
const fail = (status, error) => json({ error }, status);
const validCode = code => typeof code === "string" && code.length === 8 && [...code].every(c => LETTERS.includes(c));
const hex = bytes => [...new Uint8Array(bytes)].map(b => b.toString(16).padStart(2, "0")).join("");
const digest = async text => hex(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text)));
const random = n => crypto.getRandomValues(new Uint8Array(n));
const validTrip = id => typeof id === "string" && /^[0-9a-f]{32}$/.test(id);
const validWho = who => typeof who === "string" && /^[0-9a-f]{24,64}$/.test(who);
const newCode = () => [...random(8)].map(b => LETTERS[b & 31]).join("");

function cleanName(value) {
  const name = String(value || "").replace(/[\u0000-\u001f<>&"']/g, "").trim().slice(0, 16);
  return name || "Ilun";
}
function cleanLook(value) {
  const look = { cat: value && typeof value.cat === "object" && value.cat ? value.cat : {}, stage: STAGES.includes(value && value.stage) ? value.stage : "adult" };
  return JSON.stringify(look).length <= 1500 ? look : { cat: {}, stage: "adult" };
}
function cleanMessage(m) {
  if (!m || !KINDS.has(m.t)) return null;
  const out = {};
  for (const key of FIELDS) if (m[key] !== undefined) out[key] = m[key];
  if (out.look) out.look = cleanLook(out.look);
  if (out.memo) out.memo = Array.isArray(out.memo) ? out.memo.filter(k => typeof k === "string" && k.length <= 8).slice(0, 8) : [];
  return JSON.stringify(out).length <= 1800 ? out : null;
}

export class Pet extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.hits = [];
  }
  peer(code) { return this.env.PET.get(this.env.PET.idFromName(code)); }
  async me() { return (await this.ctx.storage.get("me")) || null; }
  async friends() { return (await this.ctx.storage.get("friends")) || {}; }
  online() { return this.ctx.getWebSockets().length > 0; }
  busy(limit, span) {
    const now = Date.now();
    this.hits = this.hits.filter(t => now - t < span);
    this.hits.push(now);
    return this.hits.length > limit;
  }
  async touch(me) {
    if (Date.now() - (me.seen || 0) < DAY) return;
    me.seen = Date.now();
    await this.ctx.storage.put("me", me);
    await this.ctx.storage.setAlarm(Date.now() + IDLE_DAYS * DAY);
  }

  async create(code, name, look) {
    if (await this.me()) return null;
    const secret = hex(random(24));
    await this.ctx.storage.put("me", { code, name: cleanName(name), look: cleanLook(look), hash: await digest(secret), seen: Date.now() });
    await this.ctx.storage.setAlarm(Date.now() + IDLE_DAYS * DAY);
    return secret;
  }
  async allowed(secret) {
    const me = await this.me();
    if (!me || !secret || await digest(secret) !== me.hash) return null;
    await this.touch(me);
    return me;
  }

  async knock(from, name, look) {
    const me = await this.me(), friends = await this.friends();
    if (!me) return "unknown";
    const known = friends[from];
    if (known && known.state === "ok") return "ok";
    if (!known && Object.keys(friends).length >= MAX_FRIENDS) return "full";
    const both = known && known.state === "wait";
    friends[from] = { state: both ? "ok" : "asked", name, look };
    await this.ctx.storage.put("friends", friends);
    this.tell({ t: "friends" });
    return both ? "ok" : "wait";
  }
  async accepted(from, name, look) {
    const friends = await this.friends();
    if (!friends[from] || friends[from].state !== "wait") return false;
    friends[from] = { state: "ok", name, look };
    await this.ctx.storage.put("friends", friends);
    this.tell({ t: "friends" });
    return true;
  }
  async dropped(from) {
    const friends = await this.friends();
    if (!friends[from]) return;
    delete friends[from];
    await this.ctx.storage.put("friends", friends);
    this.tell({ t: "friends" });
  }
  async renamed(from, name, look) {
    const friends = await this.friends();
    if (!friends[from]) return;
    friends[from].name = name; friends[from].look = look;
    await this.ctx.storage.put("friends", friends);
  }
  async deliver(from, m) {
    const friends = await this.friends(), who = friends[from];
    if (!who || who.state !== "ok") return false;
    return this.tell({ ...m, from: "@" + from, name: who.name, to: "@me" });
  }
  async card(from) {
    const friends = await this.friends(), who = friends[from];
    if (!who || who.state !== "ok") return false;
    const cards = ((await this.ctx.storage.get("cards")) || []).filter(c => c.from !== from && Date.now() - c.at < CARD_DAYS * DAY);
    cards.push({ from, at: Date.now() });
    await this.ctx.storage.put("cards", cards.slice(-MAX_CARDS));
    this.tell({ t: "cards" });
    return true;
  }
  tell(m) {
    const sockets = this.ctx.getWebSockets();
    for (const ws of sockets) { try { ws.send(JSON.stringify(m)); } catch (e) {} }
    return sockets.length > 0;
  }

  async list() {
    const friends = await this.friends(), out = [];
    for (const [code, f] of Object.entries(friends)) out.push({ code, name: f.name, look: f.look, state: f.state, online: f.state === "ok" ? await this.peer(code).online() : false });
    const cards = ((await this.ctx.storage.get("cards")) || []).filter(c => friends[c.from] && Date.now() - c.at < CARD_DAYS * DAY).map(c => ({ from: c.from, name: friends[c.from].name, at: c.at }));
    return { friends: out, cards };
  }
  async erase() {
    const me = await this.me(), friends = await this.friends();
    if (me) for (const code of Object.keys(friends)) { try { await this.peer(code).dropped(me.code); } catch (e) {} }
    for (const ws of this.ctx.getWebSockets()) { try { ws.close(1000, "gone"); } catch (e) {} }
    await this.ctx.storage.deleteAlarm();
    await this.ctx.storage.deleteAll();
  }
  async alarm() {
    const me = await this.me();
    if (!me) return;
    if (Date.now() - me.seen >= IDLE_DAYS * DAY) return this.erase();
    await this.ctx.storage.setAlarm(me.seen + IDLE_DAYS * DAY);
  }

  async act(secret, action, body) {
    const me = await this.allowed(secret);
    if (!me) return { status: 401, error: "key" };
    if (action !== "friends" && this.busy(30, 60000)) return { status: 429, error: "slow" };
    const friends = await this.friends(), to = body && body.to;
    if (action === "friends") return { data: await this.list() };
    if (action === "seen") { await this.ctx.storage.delete("cards"); return { data: {} }; }
    if (action === "erase") { await this.erase(); return { data: {} }; }
    if (action === "profile") {
      me.name = cleanName(body.name); me.look = cleanLook(body.look);
      await this.ctx.storage.put("me", me);
      for (const code of Object.keys(friends)) { try { await this.peer(code).renamed(me.code, me.name, me.look); } catch (e) {} }
      return { data: { name: me.name } };
    }
    if (!validCode(to) || to === me.code) return { status: 400, error: "code" };
    if (action === "ask") {
      if (friends[to] && friends[to].state === "ok") return { data: { state: "ok" } };
      if (!friends[to] && Object.keys(friends).length >= MAX_FRIENDS) return { status: 409, error: "full" };
      if (friends[to] && friends[to].state === "asked") return this.act(secret, "answer", { to, yes: true });
      const state = await this.peer(to).knock(me.code, me.name, me.look);
      if (state === "unknown") return { status: 404, error: "unknown" };
      if (state === "full") return { status: 409, error: "theirs" };
      friends[to] = { state: state === "ok" ? "ok" : "wait", name: "", look: null };
      await this.ctx.storage.put("friends", friends);
      return { data: { state: friends[to].state } };
    }
    if (action === "answer") {
      if (!friends[to] || friends[to].state !== "asked") return { status: 404, error: "none" };
      if (!body.yes) { delete friends[to]; await this.ctx.storage.put("friends", friends); await this.peer(to).dropped(me.code); return { data: {} }; }
      if (!await this.peer(to).accepted(me.code, me.name, me.look)) { delete friends[to]; await this.ctx.storage.put("friends", friends); return { status: 404, error: "none" }; }
      friends[to].state = "ok";
      await this.ctx.storage.put("friends", friends);
      return { data: { state: "ok" } };
    }
    if (action === "drop") {
      if (friends[to]) { delete friends[to]; await this.ctx.storage.put("friends", friends); await this.peer(to).dropped(me.code); }
      return { data: {} };
    }
    if (action === "card") {
      if (!friends[to] || friends[to].state !== "ok") return { status: 404, error: "none" };
      return { data: { left: await this.peer(to).card(me.code) } };
    }
    return { status: 404, error: "route" };
  }

  async fetch(request) {
    if (request.headers.get("Upgrade") !== "websocket") return fail(400, "socket");
    if (!await this.me()) return fail(404, "unknown");
    const pair = new WebSocketPair();
    this.ctx.acceptWebSocket(pair[1]);
    pair[1].serializeAttachment({ ok: false });
    return new Response(null, { status: 101, webSocket: pair[0] });
  }
  async webSocketMessage(ws, text) {
    if (typeof text !== "string" || text.length > 2400) return ws.close(1009, "size");
    let m;
    try { m = JSON.parse(text); } catch (e) { return; }
    const state = ws.deserializeAttachment() || {};
    if (!state.ok) {
      const me = await this.allowed(m && m.key);
      if (!me) return ws.close(1008, "key");
      ws.serializeAttachment({ ok: true });
      return ws.send(JSON.stringify({ t: "ready", code: me.code }));
    }
    if (this.busy(60, 20000)) return;
    const me = await this.me(), friends = await this.friends(), clean = cleanMessage(m);
    if (!me || !clean) return;
    if (clean.t === "hello") {
      for (const [code, f] of Object.entries(friends)) if (f.state === "ok") { try { await this.peer(code).deliver(me.code, { t: "hello" }); } catch (e) {} }
      return;
    }
    const to = typeof m.to === "string" && m.to[0] === "@" ? m.to.slice(1) : "";
    if (!validCode(to) || !friends[to] || friends[to].state !== "ok") return;
    try { await this.peer(to).deliver(me.code, clean); } catch (e) {}
  }
  webSocketClose(ws) { try { ws.close(); } catch (e) {} }
  webSocketError() {}
}

export class Trip extends DurableObject {
  async trip() { return (await this.ctx.storage.get("trip")) || null; }
  async leave(box) {
    if (await this.trip()) return false;
    await this.ctx.storage.put("trip", { state: "waiting", box, at: Date.now() });
    await this.ctx.storage.setAlarm(Date.now() + TRIP_DAYS * DAY);
    return true;
  }
  async take(who) {
    const trip = await this.trip();
    if (!trip) return { state: "none" };
    if (trip.state === "waiting") {
      await this.ctx.storage.put("trip", { ...trip, state: "taken", taker: who });
      await this.ctx.storage.setAlarm(Date.now() + TRIP_DAYS * DAY);
      return { state: "taken", box: trip.box };
    }
    if (trip.state === "taken" && trip.taker === who) return { state: "taken", box: trip.box };
    return { state: "gone" };
  }
  async done(who) {
    const trip = await this.trip();
    if (!trip) return { state: "none" };
    if (trip.state === "taken" && trip.taker === who) {
      await this.ctx.storage.deleteAlarm();
      await this.ctx.storage.put("trip", { state: "gone", at: Date.now() });
      return { state: "gone" };
    }
    return { state: trip.state === "gone" ? "gone" : "busy" };
  }
  async state() {
    const trip = await this.trip();
    return { state: trip ? trip.state : "none" };
  }
  async alarm() {
    const trip = await this.trip();
    if (!trip) return;
    if (trip.state === "waiting") return this.ctx.storage.deleteAll();
    if (trip.state === "taken") await this.ctx.storage.put("trip", { state: "gone", at: Date.now() });
  }
}

export class Quota extends DurableObject {
  async take(limit) {
    const n = (await this.ctx.storage.get("n")) || 0;
    if (n >= limit) return false;
    await this.ctx.storage.put("n", n + 1);
    if (!n) await this.ctx.storage.setAlarm(Date.now() + 2 * DAY);
    return true;
  }
  async alarm() { await this.ctx.storage.deleteAll(); }
}

export default {
  async fetch(request, env) {
    if (request.method === "OPTIONS") return new Response(null, { status: 204, headers: CORS });
    const url = new URL(request.url), parts = url.pathname.split("/").filter(Boolean);
    const stub = code => env.PET.get(env.PET.idFromName(code));
    let body = {};
    if (request.method === "POST") {
      const text = await request.text();
      if (text.length > (parts[0] === "trip" ? MAX_BOX + 200 : parts[0] === "imagine" ? MAX_PHOTO + 6000 : 3000)) return fail(413, "size");
      try { body = text ? JSON.parse(text) : {}; } catch (e) { return fail(400, "json"); }
    }
    if (!parts.length) return json({ service: "ilun-relay" });
    if (request.method === "POST" && parts[0] === "new" && parts.length === 1) {
      for (let i = 0; i < 4; i++) {
        const code = newCode(), secret = await stub(code).create(code, body.name, body.look);
        if (secret) return json({ code, key: secret });
      }
      return fail(503, "retry");
    }
    if (parts[0] === "imagine") {
      if (request.method !== "POST" || parts.length !== 1) return fail(404, "route");
      const prompt = typeof body.prompt === "string" ? body.prompt.trim().slice(0, MAX_PROMPT) : "";
      if (body.photo !== undefined && !validPhoto(body.photo)) return fail(400, "photo");
      if (!body.photo && !prompt) return fail(400, "empty");
      const day = new Date().toISOString().slice(0, 10), quota = name => env.QUOTA.get(env.QUOTA.idFromName(day + "|" + name));
      if (!await quota(await digest(request.headers.get("CF-Connecting-IP") || "none")).take(IDEAS_EACH)) return fail(429, "quota");
      if (!await quota("all").take(IDEAS_ALL)) return fail(429, "busy");
      try {
        const look = await imagine(env.AI, { photo: body.photo, prompt, now: body.now, lang: body.lang });
        return look ? json(look) : fail(502, "ai");
      } catch (e) { return fail(502, "ai"); }
    }
    if (parts[0] === "trip") {
      if (!validTrip(parts[1]) || parts.length > 3) return fail(404, "route");
      const trip = env.TRIP.get(env.TRIP.idFromName(parts[1]));
      if (request.method === "GET" && parts.length === 2) return json(await trip.state());
      if (request.method !== "POST" || parts.length !== 3) return fail(404, "route");
      if (parts[2] === "leave") {
        if (typeof body.box !== "string" || !body.box || body.box.length > MAX_BOX) return fail(400, "box");
        return await trip.leave(body.box) ? json({ state: "waiting" }) : fail(409, "taken");
      }
      if (!validWho(body.who)) return fail(400, "who");
      if (parts[2] === "take") return json(await trip.take(body.who));
      if (parts[2] === "done") return json(await trip.done(body.who));
      return fail(404, "route");
    }
    if (parts[0] !== "p" || !validCode(parts[1]) || parts.length !== 3) return fail(404, "route");
    if (parts[2] === "ws" && request.method === "GET") return stub(parts[1]).fetch(request);
    const secret = (request.headers.get("Authorization") || "").replace(/^Bearer /, "");
    const action = request.method === "DELETE" ? "erase" : parts[2];
    if (request.method === "GET" && action !== "friends") return fail(404, "route");
    if (request.method === "DELETE" && parts[2] !== "me") return fail(404, "route");
    const result = await stub(parts[1]).act(secret, action, body);
    return result.error ? fail(result.status, result.error) : json(result.data);
  }
};
