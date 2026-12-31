const MODEL = "@cf/meta/llama-4-scout-17b-16e-instruct";
const HEX = /^#[0-9a-f]{6}$/i;
const PHOTO = /^data:image\/(jpeg|png|webp);base64,[A-Za-z0-9+/=]+$/;
const SPECIES = ["cat", "dog", "rabbit", "mouse", "bird", "iguana", "spider"];
const MARKS = ["", "bolt", "star", "moon", "heart"], COATS = ["", "tabby", "tortie"];
const CAT_COLORS = ["fur", "eye", "accent", "horn", "markColor"], FIG_COLORS = ["hair", "skin", "eye", "top", "legs", "shoes"];
const ROOMS = [
  ["living room", ["walls", "accent wall", "sofa", "floor", "rug"]],
  ["kitchen", ["walls", "coloured wall", "dresser", "floor"]],
  ["child bedroom", ["walls", "curtain", "bed", "sheet", "floor"]],
  ["garden", ["hedge", "lawn", "brick wall"]],
  ["adult bedroom", ["walls", "sheet", "floor"]],
  ["cellar", ["stone", "floor"]],
  ["roof", ["roof tiles", "river", "hills"]],
];
export const MAX_PHOTO = 500000, MAX_PROMPT = 600;

const system = lang => `You set up a small pixel art virtual pet and its home. You never draw anything: you only choose settings from a fixed list. Reply with one JSON object and nothing else.

Fields, all optional. Include only what should change.
- "name": the pet's name, 12 characters at most. Only when the user asks for a name.
- "species": one of ${SPECIES.join(", ")}.
- "fur", "eye", "accent": colours as #rrggbb. The accent colours a secondary part: tail tip, ears, crest or wings.
- "coat": "" for plain, "tabby" for stripes, "tortie" for tortoiseshell patches. Cats only.
- "wings", "horns": true or false. They are fantasy features: false for a real animal unless the user asks. "horn" is their colour.
- "mark": a mark on the forehead, one of "", "bolt", "star", "moon", "heart". "markColor" is its colour.
- "people": up to two objects { "who": 0 for the adult or 1 for the child, "name", "hair", "skin", "eye", "top", "legs", "shoes" as #rrggbb, "glasses" true or false }.
- "rooms": a list of { "room": number, "part": number, "color": "#rrggbb" }. Rooms and their parts:
${ROOMS.map(([name, parts], n) => `  ${n} ${name}: ${parts.map((p, i) => `${i} ${p}`).join(", ")}`).join("\n")}
- "note": one short friendly sentence in ${lang === "en" ? "English" : "French"} saying what you did, 140 characters at most. Address the user politely${lang === "en" ? "" : ', with "vous", never "tu"'}.

With a photo: it shows what the pet should look like. Choose the closest species. Use the real dominant coat colour for the fur, so a black animal stays near #1c1a26 and a white one near #f2ede4. Use the real eye colour, brightened a little so it reads on a tiny sprite. Set the coat for a striped or patched cat. If the photo shows a place rather than an animal, or the user asks for it, choose room colours that match it. Set people only when the user asks.

With current settings and a request for a change: return only the fields that change and leave the rest out. Change only what was asked: if the user names the walls and the sofa, leave the floor and the rug alone.

When the fur changes, also set an accent that goes with it, a darker or lighter shade of the fur or a colour the user named.

A named colour must be recognisably that colour: night blue is a deep blue like #1f2d5a and not black, mustard is #d4a017, sage green is #a9b89a, duck blue is #1f7a8c, ginger is #d9822b, grey is #8a8f98. Choose pleasant colours that stay readable in pixel art. If the request has nothing to do with the pet, its people or its home, change nothing and say so kindly in the note.`;

const pick = (value, list) => typeof value === "string" && list.includes(value) ? value : undefined;
const color = value => typeof value === "string" && HEX.test(value) ? value.toLowerCase() : undefined;
const flag = value => typeof value === "boolean" ? value : undefined;
const short = (value, n) => typeof value === "string" && value.trim() ? value.trim().slice(0, n) : undefined;
const prune = o => Object.fromEntries(Object.entries(o).filter(([, v]) => v !== undefined));

function clean(out) {
  const cat = prune({ species: pick(out.species, SPECIES), coat: pick(out.coat, COATS), mark: pick(out.mark, MARKS), wings: flag(out.wings), horns: flag(out.horns),
                      ...Object.fromEntries(CAT_COLORS.map(k => [k, color(out[k])])) });
  const figs = [{}, {}];
  for (const p of Array.isArray(out.people) ? out.people.slice(0, 2) : []) {
    if (!p || (p.who !== 0 && p.who !== 1)) continue;
    figs[p.who] = prune({ name: short(p.name, 12), glasses: flag(p.glasses), ...Object.fromEntries(FIG_COLORS.map(k => [k, color(p[k])])) });
  }
  const rooms = [];
  for (const r of Array.isArray(out.rooms) ? out.rooms.slice(0, 30) : []) {
    if (!r || !Number.isInteger(r.room) || !ROOMS[r.room] || !Number.isInteger(r.part) || !ROOMS[r.room][1][r.part] || !color(r.color)) continue;
    rooms.push({ room: r.room, part: r.part, color: color(r.color) });
  }
  return prune({ name: short(out.name, 12), cat, figs, rooms, note: short(out.note, 160) });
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
  const ask = `Current settings: ${JSON.stringify(now || {}).slice(0, 2500)}\nRequest: ${prompt || "Make the pet look like the photo."}`;
  const content = photo ? [{ type: "text", text: ask }, { type: "image_url", image_url: { url: photo } }] : ask;
  const result = await ai.run(MODEL, { messages: [{ role: "system", content: system(lang) }, { role: "user", content }], max_tokens: 700, temperature: 0.4, response_format: { type: "json_object" } });
  const out = parse(result);
  return out && typeof out === "object" ? clean(out) : null;
}
