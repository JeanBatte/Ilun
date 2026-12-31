const MODEL = "@cf/google/gemma-4-26b-a4b-it";
const HEX = /^#[0-9a-f]{6}$/i;
const PHOTO = /^data:image\/(jpeg|png|webp);base64,[A-Za-z0-9+/=]+$/;
const SPECIES = ["cat", "dog", "rabbit", "mouse", "bird", "iguana", "spider"];
const MARKS = ["", "bolt", "star", "moon", "heart", "diamond", "paw"], COATS = ["", "tabby", "tortie", "spots", "mask", "bicolor", "patch"];
const ACCS = ["", "bow", "flower", "crown", "beanie", "glasses", "collar", "scarf"];
const CAT_COLORS = ["fur", "eye", "accent", "horn", "markColor", "belly", "coatColor", "coatColor2", "accColor", "accColor2"], FIG_COLORS = ["hair", "skin", "eye", "top", "legs", "shoes", "motifColor", "hatColor", "hatColor2"];
const STYLES = ["none", "long", "bob", "short", "curly", "bun", "pigtails"], OUTFITS = ["tee", "sweater", "dress", "shorts"], MOTIFS = ["", "heart", "star", "stripes"], HATS = ["", "beanie", "cap", "crown", "bow", "flower"];
const ROOMS = [
  ["living room", ["walls", "accent wall", "sofa", "floor", "rug"]],
  ["kitchen", ["walls", "coloured wall", "dresser", "floor"]],
  ["child bedroom", ["walls", "curtain", "bed", "sheet", "floor"]],
  ["garden", ["hedge", "lawn", "brick wall"]],
  ["adult bedroom", ["walls", "sheet", "floor"]],
  ["cellar", ["stone", "floor"]],
  ["roof", ["roof tiles", "river", "hills"]],
];
const OUTSIDE = ["mountain", "hill", "tree", "pine", "palm", "bush", "rock", "cloud", "sun", "water", "path", "tent", "fire", "fence", "house", "flowers", "cactus", "snowman", "boat", "mushroom", "bench", "streetlamp", "building"];
const INSIDE = ["window", "picture", "shelf", "clock", "hanging", "curtain", "table", "chair", "cabinet", "bookcase", "fridge", "stove", "plant", "lamp", "rug", "door", "fireplace", "tv", "bathtub", "aquarium"];
const THINGS = [...OUTSIDE, ...INSIDE, "box"], BEDS = ["sofa", "bed", "hammock", "moss", "bag", "blanket"];
export const MAX_PHOTO = 500000, MAX_PROMPT = 600;

const system = lang => `You set up a small pixel art virtual pet and its home. You never draw anything: you only choose settings from a fixed list. Reply with one JSON object and nothing else.

Fields, all optional. Include only what should change.
- "name": the pet's name, 12 characters at most. Only when the user asks for a name.
- "species": one of ${SPECIES.join(", ")}.
- "fur", "eye", "accent": colours as #rrggbb. The accent colours a secondary part: tail tip, ears, crest or wings.
- "belly": the colour of the belly when it differs from the fur, such as a white belly.
- "coat": the pattern of the fur, for any species: "" plain, "tabby" stripes, "tortie" tortoiseshell patches, "spots" round spots, "mask" a darker face and tail like a Siamese, "bicolor" a blaze on the nose with a light muzzle and tail tip, "patch" a patch over one eye and one on the side. "coatColor" is the colour of the pattern and "coatColor2" its second colour: set them to what you see or what is asked, for example white for the blaze of a black and white cat.
- "acc": something worn, one of "", "bow", "flower", "crown", "beanie", "glasses", "collar", "scarf". "accColor" is its colour and "accColor2" the colour of its detail. Use it when the photo shows one or the user asks, or when it suits a character the user describes, such as a crown for a king.
- "wings", "horns": true or false. They are fantasy features: false for a real animal unless the user asks. "horn" is their colour.
- "mark": a mark on the forehead, one of "", "bolt", "star", "moon", "heart", "diamond", "paw". "markColor" is its colour.
- "people": up to two objects { "who": 0 for the adult or 1 for the child, "name", "hair", "skin", "eye", "top", "legs", "shoes" as #rrggbb, "glasses" true or false, "style", "beard", "cheeks", "outfit", "motif", "motifColor", "hat", "hatColor", "hatColor2" }. "style" is the haircut, one of "none" for a bald head, "long", "bob", "short", "curly", "bun", "pigtails". "beard" and "cheeks" (rosy cheeks) are true or false. "outfit" is one of "tee" (bare arms and trousers), "sweater" (long sleeves and trousers), "dress", "shorts"; "top" colours the tee, sweater or dress and "legs" the trousers, tights or shorts. "motif" on the top is one of "", "heart", "star", "stripes", in "motifColor". "hat" is one of "", "beanie", "cap", "crown", "bow", "flower", in "hatColor" with "hatColor2" for its detail. Set these from what the photo shows or what the user describes, for example a man with short hair and a beard, or a grandmother with a grey bun and glasses.
- "rooms": a list of { "room": number, "part": number, "color": "#rrggbb" }. Rooms and their parts:
${ROOMS.map(([name, parts], n) => `  ${n} ${name}: ${parts.map((p, i) => `${i} ${p}`).join(", ")}`).join("\n")}
- "places": up to two objects { "room": number from 0 to 6, "scene": a scene }. Use it when the user wants a new environment or a different place, such as a forest, a mountain, a beach, a workshop, a castle hall, or wants a place to look like a photo. A scene replaces the whole place. Room 3 must stay outside.
- "note": one short friendly sentence in ${lang === "en" ? "English" : "French"} saying what you did, 140 characters at most. Address the user politely${lang === "en" ? "" : ', with "vous", never "tu"'}.

A scene is drawn on a screen 320 wide and 208 high, x from the left, y from the top. The ground starts at y 170 outside and the floor at y 178 inside. It is { "kind": "out" or "in", "name": place name of 18 characters at most, "back": sky or wall colour, "ground": ground or floor colour, "bed": one of ${BEDS.join(", ")}, "bedColor", "things": a list of 8 to 16 objects, far ones first; fewer than 8 looks empty }.
The bed always sits at the right, from x 185 to 320, so keep tall things left of x 180.
Each thing is { "t": type, "x": left edge, "w": width, "h": height, "c": colour }. Things standing on the ground need no y. Things in the air or on a wall also take "y", their top edge, between 22 and 140.
Types for outside: mountain (w 100 to 220, h 60 to 130), hill (w 120 to 260, h 20 to 50), tree (w 40 to 60, h 70 to 120), pine (w 30 to 46, h 60 to 130), palm (w 50 to 70, h 80 to 120), bush, rock, cloud (needs y), sun (needs y), water (a pond or the sea on the ground, w 80 to 320, h 10 to 30), path, tent, fire, fence, house (also "c2" for the roof), flowers, cactus, snowman, boat (put it on water), mushroom, bench, streetlamp (h 80 to 110), building (a far tower block with lit windows, w 40 to 90, h 80 to 150).
Types for inside: window (needs y, shows the real sky), picture (y), shelf (y), clock (y), hanging (a ceiling lamp), curtain (y), table, chair, cabinet, bookcase, fridge, stove, plant, lamp, rug, door, fireplace, tv, bathtub, aquarium.
Anywhere: box (x, y, w, h, c), a plain rectangle, to build what has no type: a tower, a pillar, a boat hull, a sign, a chimney. Combine several boxes freely.
Be inventive with sizes, colours and placement so that each place has its own character: a snowy peak is a tall pale mountain on a pale ground, a desert is sand coloured hills with rocks and cactuses, a city street is buildings of several heights with streetlamps and a bench, a castle hall is grey walls with curtains and box pillars.
Example: { "kind": "out", "name": "Clairière", "back": "#cfe6dc", "ground": "#4f8a48", "bed": "hammock", "things": [{ "t": "hill", "x": -20, "w": 240, "h": 36, "c": "#6f9a72" }, { "t": "pine", "x": 4, "w": 40, "h": 126, "c": "#2f6b52" }, { "t": "tree", "x": 92, "w": 54, "h": 110, "c": "#4c8a4a" }, { "t": "rock", "x": 150, "w": 30, "h": 18, "c": "#8c8a86" }, { "t": "fire", "x": 118, "w": 24, "h": 26, "c": "#ff8a2a" }] }

With a photo: it shows what the pet should look like. Choose the closest species. Use the real dominant coat colour for the fur, so a black animal stays near #1c1a26 and a white one near #f2ede4. Use the real eye colour, brightened a little so it reads on a tiny sprite. Set the coat for a striped or patched cat. If the photo shows a place rather than an animal (a room, a garden, a street, a landscape), leave the pet alone and rebuild that place as a scene in "places", in the room named by the user or in "lookingAt": take the sky or wall colour and the ground colour from the photo, then place the main things you see with the closest types, at about the same positions from left to right and with their real colours. Set people only when the user asks.

The current settings list the seven place names in "placeNames". "lookingAt" is the room on the user's screen: "here" or "this place" means that room, and a new environment with no room named goes there, or to room 4 when there is no "lookingAt". "sceneLookedAt" is its present scene: any request about the place on screen (add, remove, move, recolour, sky, ground) is answered in "places" with that whole scene copied and the change really made in it: a new thing appended to "things", a new "back" colour for the sky or walls. Never say in the note that something was done unless the JSON you return does it. Never call the user Monsieur or Madame.

With current settings and a request for a change: return only the fields that change and leave the rest out. Change only what was asked: if the user names the walls and the sofa, leave the floor and the rug alone.

When the fur changes, also set an accent that goes with it, a darker or lighter shade of the fur or a colour the user named.

A named colour must be recognisably that colour: night blue is a deep blue like #1f2d5a and not black, mustard is #d4a017, sage green is #a9b89a, duck blue is #1f7a8c, ginger is #d9822b, grey is #8a8f98. Choose pleasant colours that stay readable in pixel art. If the request has nothing to do with the pet, its people or its home, change nothing and say so kindly in the note.`;

const pick = (value, list) => typeof value === "string" && list.includes(value) ? value : undefined;
const color = value => typeof value === "string" && HEX.test(value) ? value.toLowerCase() : undefined;
const flag = value => typeof value === "boolean" ? value : undefined;
const short = (value, n) => typeof value === "string" && value.trim() ? value.trim().slice(0, n) : undefined;
const num = value => Number.isFinite(value) ? Math.max(-400, Math.min(400, Math.round(value))) : undefined;
const prune = o => Object.fromEntries(Object.entries(o).filter(([, v]) => v !== undefined));

function clean(out) {
  const cat = prune({ species: pick(out.species, SPECIES), coat: pick(out.coat, COATS), acc: pick(out.acc, ACCS), mark: pick(out.mark, MARKS), wings: flag(out.wings), horns: flag(out.horns),
                      ...Object.fromEntries(CAT_COLORS.map(k => [k, color(out[k])])) });
  const figs = [{}, {}];
  for (const p of Array.isArray(out.people) ? out.people.slice(0, 2) : []) {
    if (!p || (p.who !== 0 && p.who !== 1)) continue;
    figs[p.who] = prune({ name: short(p.name, 12), glasses: flag(p.glasses), beard: flag(p.beard), cheeks: flag(p.cheeks), style: pick(p.style, STYLES), outfit: pick(p.outfit, OUTFITS), motif: pick(p.motif, MOTIFS), hat: pick(p.hat, HATS), ...Object.fromEntries(FIG_COLORS.map(k => [k, color(p[k])])) });
  }
  const rooms = [];
  for (const r of Array.isArray(out.rooms) ? out.rooms.slice(0, 30) : []) {
    if (!r || !Number.isInteger(r.room) || !ROOMS[r.room] || !Number.isInteger(r.part) || !ROOMS[r.room][1][r.part] || !color(r.color)) continue;
    rooms.push({ room: r.room, part: r.part, color: color(r.color) });
  }
  const places = [];
  for (const p of Array.isArray(out.places) ? out.places.slice(0, 2) : []) {
    const sc = p && p.scene;
    if (!sc || !Array.isArray(sc.things)) continue;
    const room = Number.isInteger(p.room) && p.room >= 0 && p.room <= 6 ? p.room : 4;
    const things = sc.things.slice(0, 28).filter(t => t && THINGS.includes(t.t)).map(t => prune({ t: t.t, x: num(t.x), y: num(t.y), w: num(t.w), h: num(t.h), c: color(t.c), c2: color(t.c2) }));
    places.push({ room, scene: prune({ kind: room === 3 || sc.kind !== "in" ? "out" : "in", name: short(sc.name, 18), back: color(sc.back), ground: color(sc.ground), bed: pick(sc.bed, BEDS), bedColor: color(sc.bedColor), things }) });
  }
  return prune({ name: short(out.name, 12), cat, figs, rooms, places, note: short(out.note, 160) });
}

function parse(result) {
  const raw = result && (result.response ?? (result.choices && result.choices[0] && result.choices[0].message && result.choices[0].message.content));
  if (raw && typeof raw === "object") return raw;
  if (typeof raw !== "string") return null;
  const from = raw.indexOf("{"), to = raw.lastIndexOf("}");
  if (from < 0 || to <= from) return null;
  try { return JSON.parse(raw.slice(from, to + 1)); } catch (e) { return null; }
}

export const validPhoto = photo => typeof photo === "string" && photo.length <= MAX_PHOTO && PHOTO.test(photo);

export async function imagine(ai, { photo, prompt, now, lang }) {
  const looking = now && Number.isInteger(now.lookingAt) && now.lookingAt >= 0 && now.lookingAt <= 6;
  const ask = `Current settings: ${JSON.stringify(now || {}).slice(0, 4500)}\nRequest: ${prompt || (looking ? "The user is choosing a place and sends this photo: rebuild what it shows as the scene of that place, in \"places\". Leave the pet and the people unchanged." : "If the photo shows an animal, make the pet look like it. If it shows a place, rebuild that place as a scene in \"places\" and leave the pet unchanged.")}`;
  const content = photo ? [{ type: "text", text: ask }, { type: "image_url", image_url: { url: photo } }] : ask;
  const result = await ai.run(MODEL, { messages: [{ role: "system", content: system(lang) }, { role: "user", content }], max_completion_tokens: 2200, temperature: 0.5, chat_template_kwargs: { enable_thinking: false }, response_format: { type: "json_object" } });
  const out = parse(result);
  const look = out && typeof out === "object" ? clean(out) : null;
  if (look && look.places && look.places.length === 1 && looking) {
    look.places[0].room = now.lookingAt;
    if (now.lookingAt === 3) look.places[0].scene.kind = "out";
  }
  return look;
}
