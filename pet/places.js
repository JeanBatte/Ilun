const Places = (() => {
  const W = 320, H = 208, BUDGET = 200, MAX_THINGS = 28;
  const HEX = /^#[0-9a-f]{6}$/i;
  const rgb = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16));
  const mix = (c, k) => c.map(v => Math.max(0, Math.min(255, Math.round(k > 1 ? v + (255 - v) * (k - 1) : v * k))));
  const INK = [34, 32, 38], WHITE = [248, 246, 240], GLOW = [255, 218, 120], WOOD = [120, 84, 56];

  const SHAPES = {
    mountain: { name: "Montagne", out: true, far: true, w: 150, h: 100, c: "#8a93a6", draw(p, o, c) {
      for (let k = 0; k < 9; k++) { const t = k / 9, w = Math.round(o.w * (1 - t)), y = o.base - Math.round(o.h * (k + 1) / 9); p(o.x + (o.w - w) / 2, y, w, Math.ceil(o.h / 9), k > 6 && o.h > 60 && c[0] <= c[2] + 30 ? WHITE : mix(c, 1 - 0.12 * (k % 2))); }
    } },
    hill: { name: "Colline", out: true, far: true, w: 160, h: 40, c: "#7ea082", draw(p, o, c) {
      for (let k = 0; k < 5; k++) { const w = Math.round(o.w * Math.sqrt(1 - (k / 5) ** 2)), y = o.base - Math.round(o.h * (k + 1) / 5); p(o.x + (o.w - w) / 2, y, w, Math.ceil(o.h / 5), c); }
    } },
    tree: { name: "Arbre", out: true, w: 46, h: 90, c: "#4c8a4a", draw(p, o, c) {
      const t = Math.max(4, o.w / 6 | 0), cx = o.x + o.w / 2;
      p(cx - t / 2, o.base - o.h * 0.5, t, o.h * 0.5, WOOD);
      p(o.x, o.base - o.h * 0.8, o.w, o.h * 0.4, c); p(o.x + o.w * 0.12, o.base - o.h, o.w * 0.76, o.h * 0.3, c); p(o.x + o.w * 0.1, o.base - o.h * 0.5, o.w * 0.8, o.h * 0.14, mix(c, 0.8));
      p(o.x + o.w * 0.2, o.base - o.h * 0.9, o.w * 0.3, o.h * 0.1, mix(c, 1.25));
    } },
    pine: { name: "Sapin", out: true, w: 40, h: 100, c: "#2f6b52", draw(p, o, c) {
      const cx = o.x + o.w / 2;
      p(cx - 3, o.base - o.h * 0.2, 6, o.h * 0.2, WOOD);
      for (let k = 0; k < 5; k++) { const w = o.w * (1 - k / 5.5); p(cx - w / 2, o.base - o.h * (0.2 + 0.16 * (k + 1)), w, o.h * 0.17, mix(c, 1 - 0.1 * (k % 2))); }
    } },
    palm: { name: "Palmier", out: true, w: 60, h: 110, c: "#3f9a5a", draw(p, o, c) {
      const cx = o.x + o.w / 2, top = o.base - o.h;
      for (let k = 0; k < 4; k++) p(cx - 3 + k * 2 - 4, o.base - o.h * (k + 1) / 4, 6, o.h / 4 + 1, [176, 132, 84]);
      p(cx - o.w / 2, top + 6, o.w * 0.45, 6, c); p(cx + 4, top + 6, o.w * 0.45, 6, c); p(cx - o.w * 0.35, top, o.w * 0.3, 6, mix(c, 1.2)); p(cx + 6, top, o.w * 0.3, 6, mix(c, 1.2)); p(cx - 5, top - 2, 12, 10, mix(c, 0.8));
    } },
    bush: { name: "Buisson", out: true, w: 44, h: 22, c: "#488046", draw(p, o, c) { p(o.x, o.base - o.h * 0.7, o.w, o.h * 0.7, c); p(o.x + o.w * 0.15, o.base - o.h, o.w * 0.7, o.h * 0.4, c); p(o.x + o.w * 0.25, o.base - o.h * 0.85, o.w * 0.2, 3, mix(c, 1.3)); } },
    rock: { name: "Rocher", out: true, w: 36, h: 20, c: "#8c8a86", draw(p, o, c) { p(o.x, o.base - o.h * 0.65, o.w, o.h * 0.65, c); p(o.x + o.w * 0.15, o.base - o.h, o.w * 0.6, o.h * 0.45, c); p(o.x + o.w * 0.2, o.base - o.h * 0.9, o.w * 0.3, 2, mix(c, 1.3)); p(o.x, o.base - 3, o.w, 3, mix(c, 0.75)); } },
    cloud: { name: "Nuage", out: true, air: true, w: 50, h: 14, c: "#f8f6f0", draw(p, o, c) { p(o.x, o.y + o.h * 0.4, o.w, o.h * 0.6, c); p(o.x + o.w * 0.15, o.y, o.w * 0.4, o.h * 0.6, c); p(o.x + o.w * 0.5, o.y + o.h * 0.15, o.w * 0.3, o.h * 0.5, c); } },
    sun: { name: "Soleil", out: true, air: true, w: 22, h: 22, c: "#ffd84a", draw(p, o, c) { p(o.x + 3, o.y, o.w - 6, o.h, c, 2); p(o.x, o.y + 3, o.w, o.h - 6, c, 2); p(o.x + 3, o.y, o.w - 6, o.h, [240, 238, 220], 3); p(o.x, o.y + 3, o.w, o.h - 6, [240, 238, 220], 3); } },
    water: { name: "Eau", out: true, ground: true, w: 140, h: 22, c: "#5c9ad0", draw(p, o, c) { p(o.x, o.base - 2, o.w, o.h, c); for (let k = 0; k < 5; k++) p(o.x + 8 + (k * 53) % Math.max(10, o.w - 20), o.base + 2 + (k * 7) % Math.max(4, o.h - 6), 10, 1, mix(c, 1.4)); } },
    path: { name: "Chemin", out: true, ground: true, w: 60, h: 30, c: "#cdb58a", draw(p, o, c) { p(o.x, o.base, o.w, 38, c); p(o.x, o.base, 2, 38, mix(c, 0.8)); p(o.x + o.w - 2, o.base, 2, 38, mix(c, 0.8)); } },
    tent: { name: "Tente", out: true, w: 70, h: 46, c: "#e0703c", draw(p, o, c) {
      for (let k = 0; k < 6; k++) { const w = o.w * (1 - k / 6); p(o.x + (o.w - w) / 2, o.base - o.h * (k + 1) / 6, w, Math.ceil(o.h / 6), mix(c, k % 2 ? 0.9 : 1)); }
      p(o.x + o.w / 2 - 6, o.base - o.h * 0.5, 12, o.h * 0.5, INK); p(o.x + o.w / 2 - 6, o.base - o.h * 0.5, 12, o.h * 0.5, GLOW, 3);
    } },
    fire: { name: "Feu de camp", out: true, w: 24, h: 26, c: "#ff8a2a", draw(p, o, c) {
      p(o.x - 20, o.base - 34, o.w + 40, 44, [255, 200, 120], 5); p(o.x - 10, o.base - 26, o.w + 20, 30, [255, 216, 150], 5);
      p(o.x, o.base - 5, o.w, 5, WOOD); p(o.x + 4, o.base - 8, o.w - 8, 4, mix(WOOD, 0.7));
      p(o.x + 5, o.base - 18, o.w - 10, 12, c, 4); p(o.x + 8, o.base - 24, o.w - 16, 8, c, 4); p(o.x + 9, o.base - 14, o.w - 18, 7, [255, 226, 110], 4);
    } },
    fence: { name: "Barrière", out: true, w: 100, h: 24, c: "#b08a5c", draw(p, o, c) { p(o.x, o.base - o.h * 0.75, o.w, 3, c); p(o.x, o.base - o.h * 0.35, o.w, 3, c); for (let x = 0; x < o.w; x += 14) p(o.x + x, o.base - o.h, 4, o.h, mix(c, 0.85)); } },
    house: { name: "Maison", out: true, w: 80, h: 74, c: "#e6dcc4", draw(p, o, c, c2) {
      const body = o.h * 0.6;
      p(o.x, o.base - body, o.w, body, c);
      for (let k = 0; k < 4; k++) { const w = (o.w + 10) * (1 - k / 5); p(o.x + (o.w - w) / 2, o.base - body - (o.h - body) * (k + 1) / 4, w, Math.ceil((o.h - body) / 4), mix(c2, k % 2 ? 0.88 : 1)); }
      p(o.x + o.w * 0.14, o.base - body * 0.75, o.w * 0.26, body * 0.36, [70, 96, 120]); p(o.x + o.w * 0.14, o.base - body * 0.75, o.w * 0.26, body * 0.36, GLOW, 3);
      p(o.x + o.w * 0.58, o.base - body * 0.62, o.w * 0.24, body * 0.62, mix(c2, 0.7));
    }, c2: "#b85c3c" },
    flowers: { name: "Fleurs", out: true, w: 50, h: 12, c: "#ff7aa8", draw(p, o, c) { for (let k = 0; k < 5; k++) { const x = o.x + k * o.w / 5 + (k % 2) * 3; p(x + 1, o.base - o.h + 4 + (k % 2) * 2, 1, o.h - 4, [72, 128, 70]); p(x, o.base - o.h + (k % 2) * 2, 4, 4, k % 2 ? mix(c, 1.3) : c); } } },
    cactus: { name: "Cactus", out: true, w: 30, h: 60, c: "#4f9a58", draw(p, o, c) {
      const cx = o.x + o.w / 2;
      p(o.x, o.base - o.h * 0.62, o.w * 0.4, o.h * 0.12, c); p(o.x, o.base - o.h * 0.82, o.w * 0.2, o.h * 0.3, c);
      p(cx, o.base - o.h * 0.46, o.w * 0.5, o.h * 0.12, c); p(o.x + o.w * 0.8, o.base - o.h * 0.72, o.w * 0.2, o.h * 0.36, c);
      p(cx - o.w * 0.17, o.base - o.h, o.w * 0.34, o.h, c); p(cx - 1, o.base - o.h + 3, 2, o.h - 6, mix(c, 1.25)); p(cx - 2, o.base - o.h - 3, 4, 3, [255, 122, 168]);
    } },
    snowman: { name: "Bonhomme de neige", out: true, w: 30, h: 48, c: "#f8f6f0", draw(p, o, c) {
      const cx = o.x + o.w / 2;
      p(o.x, o.base - o.h * 0.5, o.w, o.h * 0.5, c); p(o.x, o.base - 3, o.w, 3, mix(c, 0.85)); p(o.x + o.w * 0.15, o.base - o.h * 0.8, o.w * 0.7, o.h * 0.34, c);
      p(o.x + o.w * 0.25, o.base - o.h, o.w * 0.5, o.h * 0.24, c); p(o.x + o.w * 0.2, o.base - o.h * 0.79, o.w * 0.6, 3, [224, 72, 60]);
      p(cx - 4, o.base - o.h * 0.94, 2, 2, INK); p(cx + 2, o.base - o.h * 0.94, 2, 2, INK); p(cx, o.base - o.h * 0.88, 5, 2, [255, 138, 42]);
    } },
    boat: { name: "Bateau", out: true, w: 70, h: 50, c: "#c8574a", draw(p, o, c) {
      const cx = o.x + o.w / 2;
      p(cx - 1, o.base - o.h, 2, o.h * 0.74, WOOD);
      for (let k = 0; k < 4; k++) p(cx + 2, o.base - o.h + k * o.h * 0.15, o.w * 0.4 * (k + 1) / 4, Math.ceil(o.h * 0.15), WHITE);
      p(o.x, o.base - o.h * 0.28, o.w, o.h * 0.16, c); p(o.x + o.w * 0.1, o.base - o.h * 0.13, o.w * 0.8, o.h * 0.13, mix(c, 0.8));
    } },
    mushroom: { name: "Champignon", out: true, w: 24, h: 26, c: "#d8483c", draw(p, o, c) {
      p(o.x + o.w * 0.35, o.base - o.h * 0.5, o.w * 0.3, o.h * 0.5, WHITE); p(o.x, o.base - o.h * 0.75, o.w, o.h * 0.3, c); p(o.x + o.w * 0.15, o.base - o.h, o.w * 0.7, o.h * 0.3, c);
      p(o.x + o.w * 0.2, o.base - o.h * 0.7, 3, 3, WHITE); p(o.x + o.w * 0.6, o.base - o.h * 0.9, 3, 3, WHITE);
    } },
    bench: { name: "Banc", out: true, w: 60, h: 26, c: "#96684a", draw(p, o, c) {
      p(o.x + 4, o.base - o.h, 3, o.h, mix(c, 0.7)); p(o.x + o.w - 7, o.base - o.h, 3, o.h, mix(c, 0.7));
      p(o.x, o.base - o.h, o.w, 4, c); p(o.x, o.base - o.h * 0.72, o.w, 3, mix(c, 0.85)); p(o.x, o.base - o.h * 0.45, o.w, 4, c);
    } },
    streetlamp: { name: "Réverbère", out: true, w: 14, h: 100, c: "#3a3a44", draw(p, o, c) {
      const cx = o.x + o.w / 2;
      p(cx - 13, o.base - o.h - 4, 26, 24, [255, 236, 170], 5); p(cx - 1, o.base - o.h + 12, 3, o.h - 12, c); p(cx - 5, o.base - 3, 10, 3, c);
      p(o.x, o.base - o.h, o.w, 4, c); p(o.x + 2, o.base - o.h + 4, o.w - 4, 10, [150, 156, 170]); p(o.x + 2, o.base - o.h + 4, o.w - 4, 10, GLOW, 3);
    } },
    building: { name: "Immeuble", out: true, far: true, w: 60, h: 130, c: "#8a93a6", draw(p, o, c) {
      p(o.x, o.base - o.h, o.w, o.h, c); p(o.x - 1, o.base - o.h - 2, o.w + 2, 3, mix(c, 0.7));
      const rows = Math.max(2, Math.min(4, Math.round(o.h / 30)));
      for (let r = 0; r < rows; r++) { const y = o.base - o.h + 8 + r * (o.h - 12) / rows; p(o.x + 5, y, o.w - 10, 8, [70, 96, 120]); if (r % 2 === 0) p(o.x + 5 + (r % 4 ? 0 : (o.w - 10) * 0.5), y, (o.w - 10) * 0.5, 8, GLOW, 3); }
    } },
    window: { name: "Fenêtre", wall: true, w: 56, h: 60, c: "#f8f6f0", draw(p, o, c) { p(o.x - 3, o.y - 3, o.w + 6, o.h + 6, c); p(o.x, o.y, o.w, o.h, [190, 222, 236], 1); p(o.x + o.w / 2 - 1, o.y, 2, o.h, c); p(o.x, o.y + o.h / 2 - 1, o.w, 2, c); p(o.x - 5, o.y + o.h + 3, o.w + 10, 3, mix(c, 0.85)); } },
    picture: { name: "Tableau", wall: true, w: 30, h: 36, c: "#e8943a", draw(p, o, c) { p(o.x, o.y, o.w, o.h, WOOD); p(o.x + 2, o.y + 2, o.w - 4, o.h - 4, c); p(o.x + o.w * 0.25, o.y + o.h * 0.3, o.w * 0.5, o.h * 0.35, mix(c, 1.35)); } },
    shelf: { name: "Étagère", wall: true, w: 60, h: 16, c: "#96684a", draw(p, o, c) { p(o.x, o.y + o.h - 3, o.w, 3, c); p(o.x + 4, o.y + o.h, 2, 5, mix(c, 0.7)); p(o.x + o.w - 6, o.y + o.h, 2, 5, mix(c, 0.7)); [[200, 88, 56], [24, 140, 132], [240, 208, 130], [116, 114, 120]].forEach((k, i) => p(o.x + 5 + i * (o.w - 10) / 4, o.y + (i % 2) * 4, Math.min(8, o.w / 6), o.h - 3 - (i % 2) * 4, k)); } },
    clock: { name: "Horloge", wall: true, w: 18, h: 18, c: "#f8f6f0", draw(p, o, c) { p(o.x, o.y, o.w, o.h, INK); p(o.x + 2, o.y + 2, o.w - 4, o.h - 4, c); p(o.x + o.w / 2 - 1, o.y + 4, 1, o.h / 2 - 3, INK); p(o.x + o.w / 2 - 1, o.y + o.h / 2, o.w / 2 - 4, 1, INK); } },
    hanging: { name: "Suspension", wall: true, w: 20, h: 40, c: "#70686a", draw(p, o, c) { const cx = o.x + o.w / 2; p(cx - 24, 30 + o.h - 20, 48, 44, [250, 238, 206], 5); p(cx, 19, 1, o.h - 14, INK); p(o.x, 19 + o.h - 14, o.w, 12, c); p(o.x + 4, 19 + o.h - 2, o.w - 8, 5, GLOW); } },
    curtain: { name: "Rideau", wall: true, w: 22, h: 110, c: "#16787c", draw(p, o, c) { p(o.x, o.y, o.w, o.h, c); for (let x = 4; x < o.w; x += 7) p(o.x + x, o.y, 2, o.h, mix(c, 0.8)); p(o.x - 2, o.y - 3, o.w + 4, 3, WOOD); } },
    table: { name: "Table", w: 70, h: 30, c: "#96684a", draw(p, o, c) { p(o.x, o.base - o.h, o.w, 4, mix(c, 1.2)); p(o.x + 4, o.base - o.h + 4, o.w - 8, 3, c); p(o.x + 6, o.base - o.h + 7, 4, o.h - 7, mix(c, 0.75)); p(o.x + o.w - 10, o.base - o.h + 7, 4, o.h - 7, mix(c, 0.75)); } },
    chair: { name: "Chaise", w: 22, h: 40, c: "#96684a", draw(p, o, c) { p(o.x, o.base - o.h, 4, o.h, mix(c, 0.8)); p(o.x, o.base - o.h * 0.45, o.w, 4, c); p(o.x + o.w - 4, o.base - o.h * 0.45, 4, o.h * 0.45, mix(c, 0.8)); p(o.x, o.base - o.h, o.w * 0.3, o.h * 0.4, c); } },
    cabinet: { name: "Meuble", w: 90, h: 40, c: "#96684a", draw(p, o, c) { p(o.x, o.base - o.h, o.w, o.h - 4, c); p(o.x - 2, o.base - o.h - 2, o.w + 4, 3, mix(c, 1.25)); const n = Math.max(1, Math.round(o.w / 32)); for (let k = 1; k < n; k++) p(o.x + k * o.w / n, o.base - o.h + 2, 1, o.h - 8, mix(c, 0.6)); for (let k = 0; k < n; k++) p(o.x + (k + 0.5) * o.w / n - 3, o.base - o.h * 0.55, 6, 2, mix(c, 0.6)); p(o.x + 4, o.base - 4, 4, 4, mix(c, 0.6)); p(o.x + o.w - 8, o.base - 4, 4, 4, mix(c, 0.6)); } },
    bookcase: { name: "Bibliothèque", w: 50, h: 110, c: "#96684a", draw(p, o, c) {
      p(o.x, o.base - o.h, o.w, o.h, c); const rows = Math.max(2, Math.round(o.h / 26)), tones = [[200, 88, 56], [24, 140, 132], [240, 208, 130], [72, 60, 88], [96, 150, 190]];
      for (let r = 0; r < rows; r++) { const y = o.base - o.h + 3 + r * (o.h - 4) / rows, hh = (o.h - 4) / rows - 4; p(o.x + 3, y, o.w - 6, hh, mix(c, 0.55)); for (let k = 0; k < 3; k++) p(o.x + 5 + k * (o.w - 10) / 3, y + 2, (o.w - 14) / 3, hh - 2, tones[(r * 2 + k) % 5]); }
    } },
    fridge: { name: "Frigo", w: 36, h: 100, c: "#dfe3e6", draw(p, o, c) { p(o.x, o.base - o.h, o.w, o.h, c); p(o.x, o.base - o.h * 0.66, o.w, 1, mix(c, 0.75)); p(o.x + o.w - 6, o.base - o.h * 0.9, 2, o.h * 0.16, mix(c, 0.6)); p(o.x + o.w - 6, o.base - o.h * 0.55, 2, o.h * 0.24, mix(c, 0.6)); } },
    stove: { name: "Cuisinière", w: 44, h: 44, c: "#dfe3e6", draw(p, o, c) { p(o.x, o.base - o.h, o.w, o.h, c); p(o.x - 1, o.base - o.h - 2, o.w + 2, 3, INK); p(o.x + 6, o.base - o.h * 0.6, o.w - 12, o.h * 0.42, INK); p(o.x + 8, o.base - o.h * 0.55, o.w - 16, o.h * 0.32, [255, 176, 96], 3); for (let k = 0; k < 3; k++) p(o.x + 7 + k * 11, o.base - o.h * 0.82, 4, 3, mix(c, 0.6)); } },
    plant: { name: "Plante", w: 26, h: 50, c: "#4c8a4a", draw(p, o, c) { p(o.x + o.w * 0.2, o.base - o.h * 0.3, o.w * 0.6, o.h * 0.3, [200, 108, 72]); p(o.x + o.w / 2 - 1, o.base - o.h * 0.7, 2, o.h * 0.4, mix(c, 0.7)); p(o.x, o.base - o.h * 0.75, o.w * 0.45, o.h * 0.25, c); p(o.x + o.w * 0.55, o.base - o.h * 0.85, o.w * 0.45, o.h * 0.25, c); p(o.x + o.w * 0.25, o.base - o.h, o.w * 0.5, o.h * 0.3, mix(c, 1.2)); } },
    lamp: { name: "Lampe", w: 26, h: 80, c: "#f6e6b8", draw(p, o, c) { const cx = o.x + o.w / 2; p(cx - 34, o.base - o.h - 16, 68, 60, [250, 238, 206], 5); p(cx - 1, o.base - o.h + 18, 2, o.h - 20, INK); p(cx - 7, o.base - 3, 14, 3, INK); p(o.x, o.base - o.h, o.w, 20, c); p(o.x + 3, o.base - o.h + 3, o.w - 6, 14, GLOW, 3); } },
    rug: { name: "Tapis", ground: true, w: 150, h: 16, c: "#be5c54", draw(p, o, c) { p(o.x, 188, o.w, o.h, c); p(o.x + 6, 191, o.w - 12, o.h - 6, mix(c, 1.25)); p(o.x + 14, 194, o.w - 28, o.h - 12, c); } },
    door: { name: "Porte", w: 40, h: 110, c: "#96684a", draw(p, o, c) { p(o.x - 3, o.base - o.h - 3, o.w + 6, o.h + 3, mix(c, 0.7)); p(o.x, o.base - o.h, o.w, o.h, c); p(o.x + 5, o.base - o.h + 6, o.w - 10, o.h * 0.4, mix(c, 0.85)); p(o.x + 5, o.base - o.h * 0.48, o.w - 10, o.h * 0.4, mix(c, 0.85)); p(o.x + o.w - 8, o.base - o.h * 0.5, 3, 3, GLOW); } },
    fireplace: { name: "Cheminée", w: 60, h: 64, c: "#b8a090", draw(p, o, c) {
      p(o.x - 6, o.base - o.h * 0.7, o.w + 12, o.h * 0.7 + 4, [255, 200, 120], 5); p(o.x, o.base - o.h, o.w, o.h, c); p(o.x - 3, o.base - o.h - 3, o.w + 6, 4, mix(c, 1.2));
      p(o.x + o.w * 0.2, o.base - o.h * 0.6, o.w * 0.6, o.h * 0.6, INK); p(o.x + o.w * 0.26, o.base - 5, o.w * 0.48, 4, WOOD);
      p(o.x + o.w * 0.32, o.base - o.h * 0.4, o.w * 0.36, o.h * 0.3, [255, 138, 42], 4); p(o.x + o.w * 0.4, o.base - o.h * 0.28, o.w * 0.2, o.h * 0.18, [255, 226, 110], 4);
    } },
    tv: { name: "Télé", w: 60, h: 50, c: "#2a2a32", draw(p, o, c) {
      p(o.x + o.w * 0.1, o.base - o.h * 0.3, o.w * 0.8, o.h * 0.3, WOOD); p(o.x + o.w / 2 - 4, o.base - o.h * 0.36, 8, o.h * 0.06, c);
      p(o.x, o.base - o.h, o.w, o.h * 0.66, c); p(o.x + 3, o.base - o.h + 3, o.w - 6, o.h * 0.66 - 6, [80, 140, 190]); p(o.x + 6, o.base - o.h + 6, o.w * 0.25, 2, [150, 200, 236]);
    } },
    bathtub: { name: "Baignoire", w: 80, h: 34, c: "#f4f4f0", draw(p, o, c) {
      p(o.x + 6, o.base - o.h * 0.18, 5, o.h * 0.18, [200, 170, 90]); p(o.x + o.w - 11, o.base - o.h * 0.18, 5, o.h * 0.18, [200, 170, 90]);
      p(o.x, o.base - o.h * 0.75, o.w, o.h * 0.6, c); p(o.x - 2, o.base - o.h * 0.8, o.w + 4, 3, mix(c, 0.88));
      p(o.x + o.w - 8, o.base - o.h, 3, o.h * 0.22, [150, 156, 166]); p(o.x + o.w - 14, o.base - o.h, 9, 3, [150, 156, 166]); p(o.x + 10, o.base - o.h * 0.92, 10, 4, WHITE);
    } },
    aquarium: { name: "Aquarium", w: 50, h: 50, c: "#5cb0d0", draw(p, o, c) {
      p(o.x, o.base - o.h * 0.4, o.w, o.h * 0.4, WOOD); p(o.x + 2, o.base - o.h, o.w - 4, o.h * 0.6, c); p(o.x + 1, o.base - o.h - 2, o.w - 2, 3, INK);
      p(o.x + 2, o.base - o.h * 0.47, o.w - 4, o.h * 0.07, [230, 210, 150]); p(o.x + o.w * 0.75, o.base - o.h * 0.75, 2, o.h * 0.28, [60, 150, 90]);
      p(o.x + o.w * 0.25, o.base - o.h * 0.8, 7, 4, [255, 140, 50]); p(o.x + o.w * 0.55, o.base - o.h * 0.64, 6, 3, [255, 220, 90]);
    } },
    box: { name: "Bloc", free: true, w: 30, h: 30, c: "#b0a090", draw(p, o, c) { p(o.x, o.y, o.w, o.h, c); } },
  };

  const BEDS = {
    sofa: { name: "Canapé", c: "#d4c6b0", draw(p, c) { p(196, 98, 124, 54, c); p(196, 96, 124, 3, mix(c, 1.2)); p(258, 100, 1, 50, mix(c, 0.88)); p(188, 152, 132, 28, mix(c, 0.88)); p(188, 150, 132, 3, c); p(188, 166, 132, 1, c); p(182, 124, 16, 58, c); p(182, 122, 16, 3, mix(c, 1.2)); p(188, 182, 4, 5, INK); } },
    bed: { name: "Lit", c: "#96c4a2", draw(p, c) { p(304, 112, 16, 72, WOOD); p(190, 150, 126, 6, WOOD); p(192, 156, 4, 28, WOOD); p(190, 136, 122, 16, WHITE); p(190, 140, 96, 14, c); p(190, 152, 122, 14, mix(c, 0.85)); p(288, 128, 24, 12, WHITE); } },
    hammock: { name: "Hamac", c: "#e2a04c", draw(p, c) { p(184, 96, 5, 92, WOOD); p(314, 96, 5, 92, WOOD); p(189, 140, 14, 4, c); p(300, 140, 14, 4, c); p(200, 144, 104, 6, c); p(210, 150, 84, 8, mix(c, 0.88)); p(224, 158, 56, 5, mix(c, 0.78)); for (let x = 208; x < 300; x += 12) p(x, 144, 2, 12, mix(c, 1.25)); } },
    moss: { name: "Lit de mousse", c: "#6a9a52", draw(p, c) { p(196, 164, 124, 18, mix(c, 0.85)); p(204, 156, 110, 12, c); p(220, 150, 80, 8, mix(c, 1.15)); for (let k = 0; k < 6; k++) p(210 + k * 17, 152 + (k % 2) * 4, 5, 2, mix(c, 1.35)); } },
    bag: { name: "Sac de couchage", c: "#3e6aa8", draw(p, c) { p(196, 172, 124, 10, [70, 74, 80]); p(200, 158, 112, 16, c); p(200, 158, 112, 3, mix(c, 1.25)); p(232, 161, 1, 12, mix(c, 0.75)); p(264, 161, 1, 12, mix(c, 0.75)); p(292, 150, 22, 12, WHITE); } },
    blanket: { name: "Plaid", c: "#c8574a", draw(p, c) { p(194, 170, 126, 12, c); for (let x = 200; x < 316; x += 18) p(x, 170, 6, 12, mix(c, 1.25)); p(194, 176, 126, 2, mix(c, 0.8)); p(290, 160, 26, 12, WHITE); } },
  };

  const clamp = (v, lo, hi, d) => Number.isFinite(+v) ? Math.max(lo, Math.min(hi, Math.round(+v))) : d;
  const color = (v, d) => typeof v === "string" && HEX.test(v) ? v.toLowerCase() : d;

  function tidy(scene) {
    if (!scene || typeof scene !== "object") return null;
    const out = scene.kind !== "in";
    const s = { kind: out ? "out" : "in", name: typeof scene.name === "string" && scene.name.trim() ? scene.name.trim().slice(0, 18) : out ? "Dehors" : "Pièce",
                back: color(scene.back, out ? "#bedeec" : "#f0e6d4"), ground: color(scene.ground, out ? "#60aa48" : "#c69462"),
                bed: BEDS[scene.bed] ? scene.bed : out ? "moss" : "sofa", bedColor: color(scene.bedColor, null), things: [] };
    if (!s.bedColor) delete s.bedColor;
    for (const t of Array.isArray(scene.things) ? scene.things.slice(0, MAX_THINGS) : []) {
      const shape = t && SHAPES[t.t];
      if (!shape) continue;
      const w = clamp(t.w, 4, 320, shape.w), h = clamp(t.h, 2, 190, shape.h), thing = { t: t.t, x: clamp(t.x, -60, 330, 100), w, h, c: color(t.c, shape.c) };
      if (shape.wall || shape.air || shape.free) thing.y = clamp(t.y, 19, 200, shape.air ? 30 : 50);
      if (shape.c2) thing.c2 = color(t.c2, shape.c2);
      s.things.push(thing);
    }
    return s;
  }

  function bounds(scene) {
    const s = tidy(scene), top = s.kind === "out" ? 170 : 178;
    return s.things.map(t => {
      const shape = SHAPES[t.t], b = [999, 999, -999, -999];
      shape.draw((x, y, w, h, c, mode = 0) => { if (mode === 5) return; b[0] = Math.min(b[0], x); b[1] = Math.min(b[1], y); b[2] = Math.max(b[2], x + w); b[3] = Math.max(b[3], y + h); },
                 { ...t, base: shape.ground ? top + 2 : shape.wall || shape.air || shape.far ? top : top + (s.kind === "out" ? 8 : 4) }, rgb(t.c), t.c2 ? rgb(t.c2) : null);
      return b;
    });
  }

  function build(scene) {
    const s = tidy(scene), rects = [], out = s.kind === "out", back = rgb(s.back), ground = rgb(s.ground), top = out ? 170 : 178;
    const push = (x, y, w, h, c, mode = 0) => { if (w >= 1 && h >= 1 && rects.length < BUDGET) rects.push([Math.round(x), Math.round(y), Math.max(1, Math.round(w)), Math.max(1, Math.round(h)), c[0], c[1], c[2], mode, 0]); };
    push(0, 0, W, H, back, out ? 1 : 0);
    push(0, 0, W, 17, [74, 52, 44]); push(0, 17, W, 2, [104, 76, 60]);
    if (out) for (let k = 0; k < 8; k++) push(30 + (k * 53) % 270, 24 + (k * 17) % 34, 2, 2, WHITE, 3);
    else { push(0, 152, W, 18, mix(back, 0.95)); push(0, 150, W, 2, mix(back, 1.2)); }
    const layer = t => { const shape = SHAPES[t.t]; return shape.ground ? 1 : shape.wall || shape.air || shape.far ? 0 : 2; };
    const put = n => { for (const t of s.things) { if (layer(t) === n) SHAPES[t.t].draw(push, { ...t, base: n === 0 ? top : n === 1 ? top + 2 : top + (out ? 8 : 4) }, rgb(t.c), t.c2 ? rgb(t.c2) : null); } };
    put(0);
    if (out) { push(0, top, W, H - top, ground); push(0, top, W, 3, mix(ground, 0.8)); for (let k = 0; k < 14; k++) push(6 + (k * 29) % 300, top + 6 + (k * 13) % 28, 5, 2, mix(ground, k % 2 ? 1.2 : 0.82)); }
    else { push(0, 170, W, 8, mix(back, 1.2)); push(0, top, W, H - top, ground); for (const y of [178, 188, 198]) push(0, y, W, 1, mix(ground, 0.85)); for (const [x, y] of [[60, 178], [200, 178], [130, 188], [270, 188], [40, 198], [180, 198]]) push(x, y, 1, 10, mix(ground, 0.85)); }
    put(1); put(2);
    const bed = BEDS[s.bed];
    bed.draw(push, rgb(s.bedColor || bed.c));
    return rects;
  }

  const STARTER = [
    { kind: "in", name: "Salon", back: "#ece6da", ground: "#c69462", bed: "sofa", things: [{ t: "window", x: 60, y: 44, w: 60, h: 64 }, { t: "plant", x: 20, h: 56 }, { t: "lamp", x: 150, h: 84 }, { t: "picture", x: 234, y: 40, c: "#6a9ab0" }, { t: "rug", x: 70, w: 170, c: "#7a8fb0" }] },
    { kind: "in", name: "Cuisine", back: "#e8ecea", ground: "#b98a6a", bed: "blanket", things: [{ t: "fridge", x: 12 }, { t: "cabinet", x: 56, w: 100, h: 44, c: "#5a8a8c" }, { t: "stove", x: 160 }, { t: "shelf", x: 62, y: 70, w: 84 }, { t: "window", x: 222, y: 46, w: 54, h: 52 }, { t: "hanging", x: 110 }] },
    { kind: "in", name: "Chambre", back: "#eee6ea", ground: "#b08860", bed: "bed", bedColor: "#8aa8d4", things: [{ t: "window", x: 30, y: 44 }, { t: "curtain", x: 96, y: 34 }, { t: "bookcase", x: 124, h: 96 }, { t: "lamp", x: 244, h: 70 }, { t: "rug", x: 40, w: 130, c: "#d48a9a" }] },
    { kind: "out", name: "Jardin", back: "#bedeec", ground: "#60aa48", bed: "moss", things: [{ t: "hill", x: -20, w: 220, h: 34 }, { t: "tree", x: 24, h: 96 }, { t: "fence", x: 84, w: 110 }, { t: "bush", x: 120 }, { t: "flowers", x: 60 }, { t: "cloud", x: 200, y: 30 }, { t: "sun", x: 270, y: 26 }] },
    { kind: "out", name: "Forêt", back: "#cfe6dc", ground: "#4f8a48", bed: "hammock", things: [{ t: "pine", x: 0, h: 130 }, { t: "pine", x: 40, h: 104, c: "#2a5c48" }, { t: "tree", x: 96, w: 54, h: 112 }, { t: "pine", x: 160, h: 122 }, { t: "bush", x: 70, w: 50 }, { t: "rock", x: 140 }, { t: "fire", x: 120 }] },
    { kind: "out", name: "Montagne", back: "#c8dcf0", ground: "#8aa070", bed: "bag", things: [{ t: "mountain", x: -30, w: 200, h: 124 }, { t: "mountain", x: 110, w: 180, h: 96, c: "#7a849a" }, { t: "pine", x: 30, h: 70 }, { t: "tent", x: 84 }, { t: "rock", x: 160, w: 30 }, { t: "cloud", x: 230, y: 28 }] },
    { kind: "out", name: "Plage", back: "#bfe6f2", ground: "#ecd9a4", bed: "blanket", bedColor: "#e8663c", things: [{ t: "water", x: 0, w: 200, h: 14, c: "#4aa8c8" }, { t: "palm", x: 20 }, { t: "palm", x: 110, h: 90 }, { t: "rock", x: 150, w: 28 }, { t: "cloud", x: 60, y: 30 }, { t: "sun", x: 250, y: 30 }] },
  ];

  return { SHAPES, BEDS, BUDGET, MAX_THINGS, STARTER, tidy, build, bounds, rgb, mix,
           starter: () => Object.fromEntries(STARTER.map((s, n) => [n, { scene: JSON.parse(JSON.stringify(s)) }])) };
})();

if (typeof Decor !== "undefined") {
  const original = Decor.rooms;
  Decor.rooms = choices => original(choices).map((rects, n) => { const mine = (choices || {})[n]; return mine && mine.scene ? Places.build(mine.scene) : rects; });
  Decor.name = (choices, n, fallback) => { const mine = (choices || {})[n]; return mine && mine.scene ? Places.tidy(mine.scene).name : fallback; };
}
