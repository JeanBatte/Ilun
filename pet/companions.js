const Companions = (() => {
  const KEY = "ilun-app-v1", FIRST = "ilun", VERSION = 3;
  const SPECIES = { chat: "cat", chien: "dog", lapin: "rabbit", souris: "mouse", oiseau: "bird", iguane: "iguana", araignee: "spider" };
  const MARKS = { eclair: "bolt", etoile: "star", lune: "moon", coeur: "heart" };
  const copy = o => JSON.parse(JSON.stringify(o));
  const lifeKey = id => id === FIRST ? "chat-noir-dragon-v1" : "ilun-life-" + id;
  const write = d => localStorage.setItem(KEY, JSON.stringify(d));
  function upgradeCharacter(p) {
    const cat = p.chat || {};
    if (cat.espece) { cat.species = SPECIES[cat.espece] || "cat"; delete cat.espece; }
    if (cat.mark) cat.mark = MARKS[cat.mark] || cat.mark;
    const figs = (p.figs || []).map(f => { const { nom, ...rest } = f; return { name: nom, ...rest }; });
    return { name: p.nom, cat, figs };
  }
  function upgrade(d) {
    const list = d.compagnons.map(c => {
      const decor = {};
      for (const [n, room] of Object.entries(c.decor || {})) {
        const { sans, ...tints } = room;
        decor[n] = sans ? { ...tints, removed: sans } : tints;
      }
      if (c.id !== FIRST) {
        const old = localStorage.getItem("ilun-vie-" + c.id);
        if (old !== null) { localStorage.setItem(lifeKey(c.id), old); localStorage.removeItem("ilun-vie-" + c.id); }
      }
      const character = upgradeCharacter(c.perso);
      if (d.v < 2 && c.id === FIRST && character.figs[0] && character.figs[0].name === "Marine") character.figs[0].glasses = false;
      return { id: c.id, character, decor, place: c.lieu || "app" };
    });
    return { v: VERSION, companions: list, devices: d.appareils || [] };
  }
  function read() {
    try {
      let d = JSON.parse(localStorage.getItem(KEY));
      if (d && Array.isArray(d.compagnons)) { d = upgrade(d); write(d); }
      if (d && Array.isArray(d.companions)) return d;
    } catch (e) {}
    const d = { v: VERSION, companions: [{ id: FIRST, character: copy(Character.DEFAULT), decor: {}, place: "app" }], devices: [] };
    write(d);
    return d;
  }
  return {
    FIRST, lifeKey, read,
    all: () => read().companions,
    find: id => read().companions.find(c => c.id === id) || null,
    create(character) {
      const d = read(), c = { id: Date.now().toString(36) + Math.floor(Math.random() * 1296).toString(36), character: copy(character || Character.DEFAULT), decor: typeof Places !== "undefined" ? Places.starter() : {}, place: "app" };
      d.companions.push(c); write(d);
      return c;
    },
    adopt(box) {
      const d = read(), taken = d.companions.some(c => c.id === box.id) || !/^[a-z0-9]{1,16}$/.test(box.id || "");
      const c = { id: taken ? Date.now().toString(36) + Math.floor(Math.random() * 1296).toString(36) : box.id, character: copy(box.character || Character.DEFAULT), decor: copy(box.decor || {}), place: "app" };
      d.companions.push(c); write(d);
      if (box.life) localStorage.setItem(lifeKey(c.id), JSON.stringify(box.life));
      return c;
    },
    home: () => read().companions.filter(c => c.place !== "away"),
    save(c) { const d = read(), i = d.companions.findIndex(x => x.id === c.id); if (i >= 0) { d.companions[i] = c; write(d); } },
    remove(id) { const d = read(); d.companions = d.companions.filter(c => c.id !== id); write(d); localStorage.removeItem(lifeKey(id)); },
    life(id) { try { return JSON.parse(localStorage.getItem(lifeKey(id))); } catch (e) { return null; } },
    intact: c => JSON.stringify(c.character, (k, v) => (k === "species" && v === "cat") || (k === "coat" && !v) ? undefined : v) === JSON.stringify(Character.DEFAULT),
  };
})();
