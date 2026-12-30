const { contextBridge, ipcRenderer } = require("electron");

contextBridge.exposeInMainWorld("ilunDesktop", { code: value => ipcRenderer.send("ble-code", String(value || "")) });
