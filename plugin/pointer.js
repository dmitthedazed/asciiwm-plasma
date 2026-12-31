// Runs inside KWin; see kwinpointer.h.
function tell(method, text) {
    callDBus("@SERVICE@", "@PATH@", "io.github.dmitthedazed.asciiwm.Pointer", method, text);
}

// At most 60 times a second, and always the last place.
const pause = new QTimer();
pause.singleShot = true;
pause.interval = 16;
pause.timeout.connect(() => {
    const p = workspace.cursorPos;
    tell("moved", p.x + " " + p.y);
});
workspace.cursorPosChanged.connect(() => {
    if (!pause.active)
        pause.start();
});

// Screens whose desktop is out of sight behind windows: a maximized one, or tiles next to each other.
let said = null;
function shows(w) {
    if (!w.normalWindow || w.minimized || w.hidden || w.opacity < 1)
        return false;
    if (!w.onAllDesktops && w.desktops.indexOf(workspace.currentDesktop) < 0)
        return false;
    if (w.activities.length && w.activities.indexOf(workspace.currentActivity) < 0)
        return false;
    return true;
}
// What is left of the rectangles in "free" once g lies over them; slivers of a pixel do not count.
function cut(free, g) {
    const left = [];
    for (const f of free) {
        const x0 = Math.max(f.x0, g.x), y0 = Math.max(f.y0, g.y), x1 = Math.min(f.x1, g.x + g.width), y1 = Math.min(f.y1, g.y + g.height);
        if (x0 >= x1 || y0 >= y1) {
            left.push(f);
            continue;
        }
        left.push({x0: f.x0, y0: f.y0, x1: f.x1, y1: y0}, {x0: f.x0, y0: y1, x1: f.x1, y1: f.y1},
                  {x0: f.x0, y0: y0, x1: x0, y1: y1}, {x0: x1, y0: y0, x1: f.x1, y1: y1});
    }
    return left.filter(r => r.x1 - r.x0 > 1 && r.y1 - r.y0 > 1);
}
function hidden(screen, windows) {
    const a = workspace.clientArea(KWin.MaximizeArea, screen, workspace.currentDesktop);
    let free = [{x0: a.x, y0: a.y, x1: a.x + a.width, y1: a.y + a.height}];
    // The largest first, so that one maximized window settles it at once.
    for (const g of windows) {
        free = cut(free, g);
        if (!free.length)
            return true;
        if (free.length > 200) // a heap of small windows
            return false;
    }
    return false;
}
const settle = new QTimer();
settle.singleShot = true;
settle.interval = 250;
settle.timeout.connect(() => {
    const windows = workspace.stackingOrder.filter(shows).map(w => w.frameGeometry).sort((a, b) => b.width * b.height - a.width * a.height);
    const names = workspace.screens.filter(s => hidden(s, windows)).map(s => s.name).join("\n");
    if (names !== said)
        tell("covered", said = names);
});
function look() {
    settle.start();
}
function watch(w) {
    if (!w.normalWindow)
        return;
    for (const change of ["frameGeometryChanged", "minimizedChanged", "outputChanged", "desktopsChanged", "activitiesChanged", "opacityChanged", "hiddenChanged"])
        if (w[change])
            w[change].connect(look);
}
workspace.stackingOrder.forEach(watch);
workspace.windowAdded.connect(w => { watch(w); look(); });
workspace.windowRemoved.connect(look);
workspace.currentDesktopChanged.connect(look);
workspace.currentActivityChanged.connect(look);
workspace.screensChanged.connect(look);
look();
