// Copyright (c) 2026 bhgv
// EN: Admit notebook navigation from native pointer and keyboard events.
// RU: Принимать навигацию по урокам из нативных событий указателя и клавиатуры.


// EN: Apply a tutorial-only control. Closing uses the existing Help action.
// RU: Выполнить локальную команду уроков. Закрытие использует действие Help.
runDesktopTutorialCommand = function(command, value) {
    if (!command.indexOf("close")) {
        desktopTutorialFocused = false;
        desktopTutorialMode = 0;
        desktopTutorialPane = false;
        var closed = desktopChromeCommands.push([1, 6, ""]);
    } else {
        if (!command.indexOf("section")) {
            desktopTutorialCategory = Math.max(0, Math.min(desktopTutorialCategories.length - 1,
                desktopTutorialCategory + value));
            desktopTutorialLesson = 0 - 1;
            desktopTutorialPage = 0;
        }
        if (!command.indexOf("lesson")) {
            var key = desktopTutorialPages[value][0];
            if (key.indexOf("global-index") == 0) {
                var ru = desktopTutorialLanguage;
                var page = _root.desktopHelpText("global/" + ["en/", "ru/"][ru] + key.substr(7) + ".md");
                var title = desktopTutorialPages[value][1 + ru];
                if (page) {
                    var state = [];
                    state.language = "as2";
                    state.history = [[title, page, ru, 0, 1]];
                    state.index = 0;
                    var note = _root.openDesktopFloatingNote(false, title, page, 40, 70, false, false, state);
                }
            } else {
                desktopTutorialLesson = value;
                desktopTutorialPage = 0;
            }
        }
        if (!command.indexOf("links")) {
            var ru = desktopTutorialLanguage;
            var key = desktopTutorialPages[value][0];
            var page = _root.desktopHelpText("tutorials/" + key + ["", ".ru"][ru] + ".md");
            var title = desktopTutorialPages[value][1 + ru];
            if (page) {
                var state = [];
                state.language = "as2";
                state.history = [[title, page, ru, 0, 1]];
                state.index = 0;
                var note = _root.openDesktopFloatingNote(false, title, page, 40, 70, false, false, state);
            }
        }
        if (!command.indexOf("list")) {
            desktopTutorialLesson = 0 - 1;
            desktopTutorialPage = 0;
        }
        if (!command.indexOf("page")) {
            desktopTutorialPage = Math.max(0, Math.min(desktopTutorialPageCount - 1, desktopTutorialPage + value));
        }
        if (!command.indexOf("language")) {
            desktopTutorialLanguage = value;
            desktopTutorialPage = 0;
        }
        if (!desktopTutorialPaint) {
            desktopTutorialPaint = setTimeout(function() {
                desktopTutorialPaint = 0;
                var pane = desktopTutorialPane;
                if (pane) {
                    var opened = _root.paintDesktopTutorial(pane);
                    var shown = _root.presentDesktopEditor(pane);
                }
            }, 1);
        }
    }
};


// EN: Map wheel and presses within the tutorial body to local commands.
// RU: Преобразовать колесо и нажатия в теле уроков в локальные команды.
routeDesktopTutorialPointer = function(kind, code, phase, x, y) {
    var pane = desktopTutorialPane;
    var consumed = false;
    var down = !(kind - 2) * !(phase - 2) * !(code - 1);
    if (!!pane * pane._visible * !desktopMenuOpen * !desktopField) {
        var body = pane.tutorial;
        var point = [x, y];
        point.x = x;
        point.y = y;
        var local = pane.globalToLocal(point);
        var inside = !Math.max(0, 0 - point.x) * !Math.max(0, point.x - pane._hitWidth) *
            !Math.max(0, 27 - point.y) * !Math.max(0, point.y - pane._hitHeight);
        var hit = !(desktopPointerPane._desktopWindowRoot - 3);
        if (down) {
            desktopTutorialFocused = !!(hit * inside);
        }
        if (hit * inside * (!(kind - 3) + !(kind - 2) * !(code - 1))) {
            if (down) {
                var depth = body.getChildDepthAtPoint(x, y);
                if (depth) {
                    var action = body.getInstanceAtDepth(depth).tutorialCommand;
                    if (action) {
                        var applied = _root.runDesktopTutorialCommand(action[0], action[1]);
                    }
                }
            }
            if (!(kind - 3)) {
                var paged = _root.runDesktopTutorialCommand("page", 2 * !!Math.max(0, 0 - hostInput.get("wheel")) - 1);
            }
            consumed = hostInput.accept();
        }
    }
    return consumed;
};


// EN: Page the focused Help window without enrolling a document command.
// RU: Листать активное окно справки без команды владельцу документа.
handleDesktopTutorialKey = function(kind, code, phase, control) {
    var handled = true;
    if (!(kind - 1) * phase) {
        if (!(code - 27)) {
            var list = _root.runDesktopTutorialCommand("list", 0);
        }
        if (!(code - 33) + !(code - 34) + !(code - 38) + !(code - 40)) {
            var page = _root.runDesktopTutorialCommand("page", 2 * (!(code - 34) + !(code - 40)) - 1);
        }
        if (control * !(code - 87)) {
            var closed = _root.runDesktopTutorialCommand("close", 0);
        }
        if (!(code - 112)) {
            handled = false;
        }
    }
    return handled;
};
