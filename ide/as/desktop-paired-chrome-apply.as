// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.

function applyDesktopChromeState(region, state) {
    var changed = false;
    var verb = state[5];
    var value = state[6];
    if (!(region - 2)) {
        desktopCameraPending = Math.max(0, desktopCameraPending - state[4]);
        if (Math.abs(state[1] - desktopLocalPan) + Math.abs(state[2] - desktopLocalScroll)) {
            desktopLocalPan = state[1];
            desktopLocalScroll = state[2];
            var camera = _root.showDesktopTable(state[1], state[2]);
            desktopTableOwned = true;
            changed = true;
        }
        if (state[7] * desktopTableOwned) {
            desktopViewportPending = true;
        }
    }
    if (!(region - 3) * Math.abs(state[2] - desktopShelfOffset)) {
        desktopShelfOffset = state[2];
        var cards = _root.showDesktopShelf(state[2]);
        changed = true;
    }
    if (!(region - 4)) {
        desktopMenuPending = Math.max(0, desktopMenuPending - state[7]);
        var geometry = state[4].join("|");
        var previous = desktopMenuBody.join("|");
        if (Math.abs(state[2] - desktopMenuOffset) + Math.abs(state[3] - desktopMenuOpen) +
            !(geometry.length - previous.length) * !(geometry.indexOf(previous) + 1) +
            Math.abs(geometry.length - previous.length)) {
            desktopMenuOffset = state[2];
            desktopMenuOpen = state[3];
            desktopMenuBody = state[4];
            var drawer = _root.showDesktopMenu(state[3], state[4], state[2]);
            changed = true;
        }
    }
    if (!(verb - 1) * !(value - 11)) {
        var maxed = _root.toggleDesktopMaximize(desktopLocalActive);
        verb = 0;
    }
    if (verb) {
        var queued = desktopChromeCommands.push([verb, value, ""]);
    }
    if (changed) {
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation, true);
    }
}
