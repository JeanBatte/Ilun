const Friends = (() => {
  const RELAY = "https://ilun-relay.arkeionsecure-cryptogato.workers.dev";
  const AGES = [["baby", 120], ["young", 600], ["adult", 6600], ["elder", Infinity]];
  const slot = id => "ilun-friend-" + id;
  const pass = id => { try { return JSON.parse(localStorage.getItem(slot(id))); } catch (e) { return null; } };
  const stage = c => { const life = Companions.life(c.id), h = life ? life.age / 3600 : 0; return AGES.find(a => h < a[1])[0]; };
  const profile = c => ({ name: c.character.name || "Ilun", look: { cat: c.character.cat, stage: stage(c) } });
  async function call(c, action, body, method) {
    const p = pass(c.id);
    if (!p) throw new Error("none");
    const r = await fetch(`${RELAY}/p/${p.code}/${action}`, { method: method || (body ? "POST" : "GET"), headers: { Authorization: "Bearer " + p.key, "Content-Type": "application/json" }, body: body ? JSON.stringify(body) : undefined });
    const data = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(data.error || "net");
    return data;
  }
  async function join(c) {
    const r = await fetch(RELAY + "/new", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(profile(c)) });
    if (!r.ok) throw new Error("net");
    const p = await r.json();
    localStorage.setItem(slot(c.id), JSON.stringify({ code: p.code, key: p.key, name: profile(c).name }));
    return p.code;
  }
  async function sync(c) {
    const p = pass(c.id), mine = profile(c);
    if (!p || p.shown === JSON.stringify(mine)) return;
    await call(c, "profile", mine);
    localStorage.setItem(slot(c.id), JSON.stringify({ ...p, shown: JSON.stringify(mine) }));
  }
  async function leave(c) {
    try { await call(c, "me", null, "DELETE"); } catch (e) { if (e.message !== "key") throw e; }
    localStorage.removeItem(slot(c.id));
  }
  function link(c, onMessage) {
    let ws = null, ready = false, wait = 2000, shut = false;
    const p = pass(c.id);
    if (!p) return null;
    const open = () => {
      if (shut) return;
      ws = new WebSocket(RELAY.replace(/^http/, "ws") + `/p/${p.code}/ws`);
      ws.onopen = () => ws.send(JSON.stringify({ key: p.key }));
      ws.onmessage = e => {
        let m;
        try { m = JSON.parse(e.data); } catch (err) { return; }
        if (m.t === "ready") { ready = true; wait = 2000; return; }
        onMessage(m);
      };
      ws.onclose = () => { ready = false; if (!shut) { setTimeout(open, wait); wait = Math.min(wait * 2, 60000); } };
    };
    open();
    return { code: p.code, send: m => { if (ready) ws.send(JSON.stringify(m)); }, close: () => { shut = true; if (ws) ws.close(); } };
  }
  return { relay: RELAY, pass, profile, call, join, sync, leave, link, forget: id => localStorage.removeItem(slot(id)), keep: (id, p, name) => localStorage.setItem(slot(id), JSON.stringify({ code: p.code, key: p.key, name })) };
})();
