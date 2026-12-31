const Character = (() => {
  const STAGES = ["baby", "young", "adult", "elder"];
  const DEFAULT = {
    name: "Ilun",
    cat: { fur: "#1c1a26", eye: "#ffc928", wings: true, wing: "#8048e0", horns: true, horn: "#f0e2c4", mark: "", markColor: "#ffe066" },
    figs: [{ name: "Marine", glasses: false, hair: "#462c26", skin: "#f6d0b2", top: "#beb0ea", legs: "#3e5496", shoes: "#faf6ec", eye: "#34283a" },
           { name: "Ondine", glasses: false, hair: "#f8de8c", skin: "#f6d0b2", top: "#26aab8", legs: "#c67048", shoes: "#ff8fb1", eye: "#3468a8" }],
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
             COAT: c.coat === "tortie" ? [217, 138, 60] : dark ? mix(fur, W, 0.3) : mix(fur, K, 0.45), COAT2: dark ? [233, 197, 143] : [44, 36, 46] };
  }
  function figColors(f) {
    const hair = hex(f.hair), skin = hex(f.skin), legs = hex(f.legs);
    return { hair, hair_hi: mix(hair, W, 0.28), SKIN: skin, SHADE: mix(skin, [176, 96, 80], 0.3), top: hex(f.top), legs, cuff: mix(legs, W, 0.3),
             shoes: hex(f.shoes), eye: hex(f.eye) };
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

  async function cat(cfg, stage, dir = "editor/") {
    const c = cfg.cat, colors = catColors(c);
    const cv = recolor(await image(`${dir}${c.species || "cat"}_${stage}_${+c.wings}${+c.horns}.png`), ROLES.cat, colors);
    if (c.coat && (c.species || "cat") === "cat") cv.getContext("2d").drawImage(recolor(await image(`${dir}coat_${c.coat}_${stage}.png`), ROLES.cat, colors), 0, 0);
    if (c.mark) cv.getContext("2d").drawImage(recolor(await image(`${dir}mark_${c.mark}_${stage}.png`), ROLES.cat, colors), 0, 0);
    return cv;
  }
  async function fig(cfg, n, dir = "editor/") {
    const f = cfg.figs[n];
    return recolor(await image(`${dir}fig_${n ? "small" : "tall"}_${+f.glasses}.png`), ROLES.fig, figColors(f));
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
  return { DEFAULT, PAL, STAGES, SPECIES, cat, fig, apply };
})();
