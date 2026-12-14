
const { app, BrowserWindow } = require("electron");

function createWindow() {
  const win = new BrowserWindow({
    width: 1000,
    height: 800
  });

  win.loadFile("s17-Cheese aging cave.html");
}

app.whenReady().then(createWindow);

app.on("window-all-closed", () => app.quit());
