const fs = require("fs");
const path = require("path");
const { execFileSync } = require("child_process");

const root = path.join(__dirname, "..");
const out = path.join(__dirname, "www");
const keep = /^pet\/(index\.html|editor\.html|simulator\.html|duo\.html|friends\.html|privacy\.html|[a-z]+\.js|extras\.png|spritesheet\.png|stages\/.+\.png|editor\/.+|family\/.+\.png)$/;
const frozen = new Set(["pet/simulator.html"]);

fs.rmSync(out, { recursive: true, force: true });
const files = execFileSync("git", ["ls-files", "pet"], { cwd: root, encoding: "utf8" }).split("\n").filter(f => keep.test(f));
for (const file of files) {
  const to = path.join(out, file.slice(4));
  fs.mkdirSync(path.dirname(to), { recursive: true });
  if (frozen.has(file)) fs.writeFileSync(to, execFileSync("git", ["show", "HEAD:" + file], { cwd: root, maxBuffer: 1 << 26 }));
  else fs.copyFileSync(path.join(root, file), to);
}
console.log(files.length + " files in www");
