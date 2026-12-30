const { app, BrowserWindow, ipcMain, shell } = require("electron");
const path = require("path");

const SERVICE = "494c554e-0001-4c61-626f-000000000001";
let code = "";

ipcMain.on("ble-code", (event, value) => { code = value.replace(/\D/g, "").slice(0, 6); });

function open() {
  const win = new BrowserWindow({
    width: 1100, height: 820, minWidth: 380, minHeight: 560, backgroundColor: "#15131c", autoHideMenuBar: true, title: "Ilun", icon: path.join(__dirname, "..", "icon.png"),
    webPreferences: { preload: path.join(__dirname, "preload.js"), contextIsolation: true, nodeIntegration: false }
  });
  const web = win.webContents;
  let pick = null, timer = null;
  web.on("select-bluetooth-device", (event, devices, callback) => {
    event.preventDefault();
    if (pick !== callback) { pick = callback; clearTimeout(timer); timer = setTimeout(() => { if (pick === callback) { pick = null; callback(""); } }, 25000); }
    if (!devices.length) return;
    clearTimeout(timer); pick = null;
    callback(devices[0].deviceId);
  });
  web.session.setPermissionCheckHandler((contents, permission) => permission === "bluetooth" || permission === "media" ? permission === "bluetooth" : true);
  web.session.setBluetoothPairingHandler((details, callback) => {
    if (details.pairingKind === "providePin") callback(code ? { confirmed: true, pin: code } : { confirmed: false });
    else callback({ confirmed: true });
  });
  web.session.setDevicePermissionHandler(() => true);
  web.setWindowOpenHandler(({ url }) => { if (/^https?:\/\//.test(url)) shell.openExternal(url); return { action: "deny" }; });
  web.on("will-navigate", (event, url) => { if (!url.startsWith("file://")) { event.preventDefault(); if (/^https?:\/\//.test(url)) shell.openExternal(url); } });
  win.loadFile(path.join(__dirname, "..", "www", "index.html"));
}

app.commandLine.appendSwitch("enable-experimental-web-platform-features");
app.whenReady().then(open);
app.on("window-all-closed", () => app.quit());
