const Character = (() => {
  const STAGES = ["baby", "young", "adult", "elder"];
  const DEFAULT = {
    name: "Ilun",
    cat: { fur: "#1c1a26", eye: "#ffc928", wings: true, wing: "#8048e0", horns: true, horn: "#f0e2c4", mark: "", markColor: "#ffe066" },
    figs: [{ name: "Marine", style: "long", outfit: "tee", motif: "", hat: "", beard: false, cheeks: false, glasses: false, hair: "#462c26", skin: "#f6d0b2", top: "#beb0ea", legs: "#3e5496", shoes: "#faf6ec", eye: "#34283a" },
           { name: "Ondine", style: "pigtails", outfit: "sweater", motif: "heart", hat: "", beard: false, cheeks: true, glasses: false, hair: "#f8de8c", skin: "#f6d0b2", top: "#26aab8", legs: "#c67048", shoes: "#ff8fb1", eye: "#3468a8" }],
  };
  const PAL = { name: "Iansã", cat: { species: "cat", fur: "#7c8294", eye: "#60e8d0", wings: true, wing: "#4896ec", horns: true, horn: "#e8eef8", mark: "bolt", markColor: "#ffe066" } };
  const hex = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16));
  const mix = (a, b, t) => a.map((v, i) => Math.round(v + (b[i] - v) * t));
  const W = [255, 255, 255], K = [0, 0, 0];

  function catColors(c) {
    const fur = hex(c.fur), dark = 0.3 * fur[0] + 0.59 * fur[1] + 0.11 * fur[2] < 110, wing = hex(c.wing), horn = hex(c.horn);
    const whisk = mix(fur, W, dark ? 0.55 : 0.7), rim = dark ? mix(fur, [190, 180, 230], 0.35) : mix(fur, K, 0.55);
    return { FUR: fur, FUR_HI: mix(fur, W, dark ? 0.14 : 0.25), RIM: rim, BELLY: mix(fur, W, dark ? 0.22 : 0.42), WING: wing, WING_DK: mix(wing, K, 0.36),
             HORN: horn, HORN_DK: mix(horn, K, 0.28), EYE: hex(c.eye), WHISK: whisk, MOUTH: dark ? whisk : rim,
             GREY: mix(fur, [205, 205, 218], dark ? 0.32 : 0.6), MARK: hex(c.markColor),
             COAT: c.coat === "tortie" ? [217, 138, 60] : dark ? mix(fur, W, 0.3) : mix(fur, K, 0.45), COAT2: dark ? [233, 197, 143] : [44, 36, 46],
             ACC: hex(c.accColor || (c.acc === "crown" ? "#ffd84a" : "#e0483c")), ACC2: hex(c.accColor2 || (c.acc === "crown" ? "#e0483c" : "#ffd84a")),
             ...(c.coat === "bicolor" ? { COAT2: 0.3 * fur[0] + 0.59 * fur[1] + 0.11 * fur[2] > 200 ? [196, 150, 104] : [248, 246, 240] } : {}),
             ...(c.belly ? { BELLY: hex(c.belly) } : {}), ...(c.coatColor ? { COAT: hex(c.coatColor) } : {}), ...(c.coatColor2 ? { COAT2: hex(c.coatColor2) } : {}),
             ...(c.coat === "bicolor" && c.coatColor ? { COAT2: hex(c.coatColor) } : {}) };
  }
  function figColors(f) {
    const hair = hex(f.hair), skin = hex(f.skin), legs = hex(f.legs);
    return { hair, hair_hi: mix(hair, W, 0.28), SKIN: skin, SHADE: mix(skin, [176, 96, 80], 0.3), top: hex(f.top), legs, cuff: mix(legs, W, 0.3),
             shoes: hex(f.shoes), eye: hex(f.eye), top2: hex(f.motifColor || "#faf6ec"),
             hat: hex(f.hatColor || (f.hat === "crown" ? "#ffd84a" : "#e0483c")), hat2: hex(f.hatColor2 || (f.hat === "crown" ? "#e0483c" : "#faf6ec")) };
  }

  const cache = {};
  const image = src => cache[src] || (cache[src] = new Promise((ok, ko) => { const i = new Image(); i.onload = () => ok(i); i.onerror = ko; i.src = src; }));
  function recolor(img, roles, colors) {
    const cv = document.createElement("canvas"); cv.width = img.width; cv.height = img.height;
    const g = cv.getContext("2d"); g.drawImage(img, 0, 0);
    const map = new Map(Object.entries(roles).map(([k, v]) => [v[0] << 16 | v[1] << 8 | v[2], colors[k]]));
    const d = g.getImageData(0, 0, cv.width, cv.height), p = d.data;
    for (let i = 0; i < p.length; i += 4) {
      if (!p[i + 3]) continue;
      const c = map.get(p[i] << 16 | p[i + 1] << 8 | p[i + 2]);
      if (c) { p[i] = c[0]; p[i + 1] = c[1]; p[i + 2] = c[2]; }
    }
    g.putImageData(d, 0, 0);
    return cv;
  }

  function onFur(base, over) {
    const cv = document.createElement("canvas"); cv.width = over.width; cv.height = over.height;
    const g = cv.getContext("2d"); g.drawImage(over, 0, 0);
    const b = document.createElement("canvas"); b.width = base.width; b.height = base.height;
    const bg = b.getContext("2d"); bg.drawImage(base, 0, 0);
    const d = g.getImageData(0, 0, cv.width, cv.height), p = d.data, q = bg.getImageData(0, 0, cv.width, cv.height).data;
    const fur = [ROLES.cat.FUR, ROLES.cat.FUR_HI].map(v => v[0] << 16 | v[1] << 8 | v[2]);
    for (let i = 0; i < p.length; i += 4) if (p[i + 3] && !(q[i + 3] && fur.includes(q[i] << 16 | q[i + 1] << 8 | q[i + 2]))) p[i + 3] = 0;
    g.putImageData(d, 0, 0);
    return cv;
  }
  async function cat(cfg, stage, dir = "editor/") {
    const c = cfg.cat, colors = catColors(c), sp = c.species || "cat";
    const base = await image(`${dir}${sp}_${stage}_${+c.wings}${+c.horns}.png`), cv = recolor(base, ROLES.cat, colors), g = cv.getContext("2d");
    if (c.coat && ROLES.coats.includes(c.coat)) { const over = await image(`${dir}coat_${c.coat}_${stage}.png`); g.drawImage(recolor(sp === "cat" ? over : onFur(base, over), ROLES.cat, colors), 0, 0); }
    if (c.mark && ROLES.marks.includes(c.mark)) g.drawImage(recolor(await image(`${dir}mark_${c.mark}_${stage}.png`), ROLES.cat, colors), 0, 0);
    if (c.acc && ROLES.accs.includes(c.acc)) g.drawImage(recolor(await image(`${dir}acc_${c.acc}_${stage}.png`), ROLES.cat, colors), 0, 0);
    return cv;
  }
  const known = (value, list, fallback) => list.includes(value) ? value : value === "" || value === "none" ? "" : fallback;
  const look = (f, n) => ({ style: known(f.style, ROLES.hairs, n ? "pigtails" : "long"), outfit: known(f.outfit, ROLES.outfits, "") || (n ? "sweater" : "tee"),
                            motif: known(f.motif, ROLES.motifs, n ? "heart" : ""), hat: known(f.hat, ROLES.hats, ""), cheeks: f.cheeks === undefined ? !!n : !!f.cheeks });
  async function fig(cfg, n, dir = "editor/") {
    const f = cfg.figs[n], l = look(f, n), path = `${dir}fig_${n ? "small" : "tall"}_`;
    const layers = [l.style && `hairb_${l.style}`, `base_${l.outfit}`, l.motif && `motif_${l.motif}`, l.cheeks && "cheeks", f.beard && "beard",
                    l.style && `hairf_${l.style}`, f.glasses && "glasses", l.hat && `hat_${l.hat}`].filter(Boolean);
    const all = await Promise.all(layers.map(name => image(`${path}${name}.png`)));
    const cv = document.createElement("canvas"); cv.width = all[0].width; cv.height = all[0].height;
    const g = cv.getContext("2d"); for (const i of all) g.drawImage(i, 0, 0);
    return recolor(cv, ROLES.fig, figColors(f));
  }

  function apply(img, fam, cfg, stages = STAGES) {
    const cut = (src, row, rows) => {
      const cv = document.createElement("canvas"); cv.width = 1536; cv.height = rows * 208;
      const g = cv.getContext("2d"); g.imageSmoothingEnabled = false;
      for (let r = 0; r < rows; r++) g.drawImage(src, 0, (row + r) * 69, 512, 69, 0, r * 208, 1536, 207);
      return cv;
    };
    for (const s of stages) cat(cfg, s).then(c => { img[s] = { b: cut(c, 0, 11), x: cut(c, 11, 7), own: true }; }).catch(() => {});
    if (stages !== STAGES) return cfg;
    fig(cfg, 0).then(c => { fam.marine = c; });
    fig(cfg, 1).then(c => { fam.ondine = c; });
    return cfg;
  }
  const SPECIES = [
    ["cat", "Chat", "bout de la queue", { fur: "#1c1a26", eye: "#ffc928", wing: "#8048e0" }],
    ["dog", "Chien", "oreilles", { fur: "#d9a060", eye: "#3c281e", wing: "#8a5a3a" }],
    ["rabbit", "Lapin", "ailes", { fur: "#f2ede4", eye: "#7a4638", wing: "#e6c8be" }],
    ["mouse", "Souris", "ailes", { fur: "#9696a2", eye: "#1e1a24", wing: "#e896aa" }],
    ["bird", "Oiseau", "huppe et queue", { fur: "#4696dc", eye: "#1e1a24", wing: "#ffc83c" }],
    ["iguana", "Iguane", "crête", { fur: "#60aa5a", eye: "#ffc928", wing: "#f0963c" }],
    ["spider", "Araignée", "ailes", { fur: "#3c3246", eye: "#78dcc8", wing: "#e2505a" }],
  ];
  return { DEFAULT, PAL, STAGES, SPECIES, cat, fig, look, apply };
})();
