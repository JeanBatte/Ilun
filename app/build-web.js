const fs = require("fs");
const path = require("path");
const { execFileSync } = require("child_process");

const www = path.join(__dirname, "www");
const out = path.join(__dirname, "web");
const head = [
  '<link rel="manifest" href="manifest.webmanifest">',
  '<link rel="icon" href="icon-192.png">',
  '<link rel="apple-touch-icon" href="icon-180.png">',
  '<meta name="apple-mobile-web-app-capable" content="yes">',
  '<meta name="mobile-web-app-capable" content="yes">',
  '<meta name="apple-mobile-web-app-title" content="Ilun">',
  '<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">',
  '<meta name="theme-color" content="#15131c">',
].join("\n");

fs.rmSync(out, { recursive: true, force: true });
fs.cpSync(www, out, { recursive: true });
for (const file of fs.readdirSync(out).filter(f => f.endsWith(".html"))) {
  const to = path.join(out, file);
  fs.writeFileSync(to, fs.readFileSync(to, "utf8").replace("<head>", "<head>\n" + head));
}
fs.writeFileSync(path.join(out, "manifest.webmanifest"), JSON.stringify({
  name: "Ilun",
  short_name: "Ilun",
  start_url: "index.html",
  scope: "./",
  display: "standalone",
  background_color: "#15131c",
  theme_color: "#15131c",
  icons: [192, 512].map(size => ({ src: `icon-${size}.png`, sizes: `${size}x${size}`, type: "image/png" })),
}, null, 2));
execFileSync("python3", [path.join(__dirname, "icon.py"), out]);
console.log("web ready");
