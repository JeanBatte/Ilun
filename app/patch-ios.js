const path = require("path");
const { execFileSync } = require("child_process");

const app = path.join(__dirname, "ios", "App", "App");
const plist = path.join(app, "Info.plist");
const set = (key, type, value) => {
  try { execFileSync("/usr/libexec/PlistBuddy", ["-c", `Delete :${key}`, plist], { stdio: "ignore" }); } catch (e) {}
  execFileSync("/usr/libexec/PlistBuddy", ["-c", `Add :${key} ${type} ${value}`, plist]);
};
set("NSBluetoothAlwaysUsageDescription", "string", "Ilun uses Bluetooth to set up the Wi-Fi of its device.");
set("NSLocalNetworkUsageDescription", "string", "Ilun talks to its device on your local network.");
set("NSAppTransportSecurity", "dict", "");
set("NSAppTransportSecurity:NSAllowsLocalNetworking", "bool", "true");
execFileSync("sips", ["-z", "1024", "1024", path.join(__dirname, "icon.png"), "--out", path.join(app, "Assets.xcassets", "AppIcon.appiconset", "AppIcon-512@2x.png")], { stdio: "ignore" });
