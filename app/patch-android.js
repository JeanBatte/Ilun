const fs = require("fs");
const path = require("path");

const file = path.join(__dirname, "android", "app", "src", "main", "AndroidManifest.xml");
let xml = fs.readFileSync(file, "utf8");
if (!xml.includes("neverForLocation")) {
  xml = xml.replace("<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\">", "<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\" xmlns:tools=\"http://schemas.android.com/tools\">");
  xml = xml.replace("    <uses-permission android:name=\"android.permission.INTERNET\" />", [
    "    <uses-permission android:name=\"android.permission.INTERNET\" />",
    "    <uses-permission android:name=\"android.permission.ACCESS_COARSE_LOCATION\" android:maxSdkVersion=\"30\" />",
    "    <uses-permission android:name=\"android.permission.ACCESS_FINE_LOCATION\" android:maxSdkVersion=\"30\" />",
    "    <uses-permission android:name=\"android.permission.BLUETOOTH_SCAN\" android:usesPermissionFlags=\"neverForLocation\" tools:targetApi=\"s\" />"
  ].join("\n"));
  fs.writeFileSync(file, xml);
}

xml = fs.readFileSync(file, "utf8");
if (!xml.includes("usesCleartextTraffic")) fs.writeFileSync(file, xml.replace("<application", "<application\n        android:usesCleartextTraffic=\"true\""));
