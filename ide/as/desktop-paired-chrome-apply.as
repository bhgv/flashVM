// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.


// EN: Apply a committed chrome region and queue its accepted commands for the desktop owner.
// RU: Применить подтверждённую область рабочего стола и передать её команды владельцу.
function applyDesktopChromeState(region, state) {
    var changed = false;
    var scrolled = false;
    if (region == 2) {
        desktopCameraPending = Math.max(0, desktopCameraPending - state[4]);
        if (state[1] != desktopLocalPan || state[2] != desktopLocalScroll) {
            desktopLocalPan = state[1];
            desktopLocalScroll = state[2];
            var camera = _root.showDesktopTable(state[1], state[2]);
            desktopTableOwned = true;
            scrolled = true;
        }
        if (state[7] && desktopTableOwned) {
            desktopViewportPending = true;
            var scheduled = _root.scheduleDesktopViewport();
        }
    }
    if (region == 3 && state[2] != desktopShelfOffset) {
        desktopShelfOffset = state[2];
        var cards = _root.showDesktopShelf(state[2]);
        changed = true;
    }
    if (region == 4) {
        desktopMenuPending = Math.max(0, desktopMenuPending - state[7]);
        var geometry = state[4].join("|");
        var previous = desktopMenuBody.join("|");
        if (state[2] != desktopMenuOffset || state[3] != desktopMenuOpen || geometry != previous) {
            var showRemote = state[3] == 5 && desktopMenuOpen != 5;
            desktopMenuOffset = state[2];
            desktopMenuOpen = state[3];
            desktopMenuBody = state[4];
            var drawer = _root.showDesktopMenu(state[3], state[4], state[2]);
            if (showRemote) {
                var remote = _root.showDesktopDebugRemote();
            }
            changed = true;
        }
    }
    var action = _root.dispatchDesktopChromeCommand(state[5], state[6]);
    if (changed) {
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation, true);
    }
    if (scrolled) {
        var preview = _root.publishDesktopCamera();
    }
}


// EN: Dispatch a committed tool action from a shelf or floating control.
// RU: Передать подтверждённую команду полки или плавающего пульта.
dispatchDesktopChromeCommand = function(verb, value) {
    if (verb == 1 && value == 11) {
        var maxed = _root.toggleDesktopMaximize(desktopLocalActive);
        verb = 0;
    }
    if (verb == 1 && (value == 6 || value == 50)) {
        var help = _root.openDesktopHelpMode(value == 50);
        verb = 0;
    }
    if (verb == 1 && value == 1) {
        var opened = _root.openDesktopWorkspaceFile();
        verb = 0;
    }
    if (verb == 1 && value == 67) {
        var displayed = _root.chooseDesktopDisDisplay();
        verb = 0;
    }
    if (verb == 1) {
        if (_root.routeDesktopProjectAction(value) || _root.routeDesktopMovieDebugMenu(value)) {
            verb = 0;
        }
    }
    if (verb == 1 && (value == 43 || value == 44)) {
        var source = _root.routeDesktopSourceBreakpoint(value);
        if (source) {
            verb = 0;
        }
    }
    if (verb == 1 && (value == 14 || value == 15 || value == 16)) {
        if (_root.routeDesktopEditorTool([verb, value, ""])) {
            verb = 0;
        }
    }
    if (verb == 1 && value == 7) {
        verb = 9;
    }
    if (verb) {
        // EN/RU: Reserve queued typing for the new pane or dialog / Сохранить ожидающий ввод для нового окна или диалога.
        var target = "|1|2|27|17|28|29|30|31|25|26|32|33|34|35|49|";
        if (verb == 1 && target.indexOf("|" + value + "|") >= 0) {
            desktopEditorInputHeld = true;
        }
        var slot = desktopEditorActive + desktopSVGActive;
        var payload = "";
        if (verb == 1 && slot && (value == 2 || value == 27)) {
            var editor = desktopEditors[slot];
            if (desktopSVG[slot]) {
                editor = desktopSVG[slot];
            }
            if (editor.instance) {
                payload = _root.desktopEditorWord(slot) + _root.desktopEditorWord(editor.instance);
            }
        }
        if (verb == 1) {
            var debugger = _root.trackDesktopAttachedMovie(value);
        }
        var queued = desktopChromeCommands.push([verb, value, payload]);
    }
};
