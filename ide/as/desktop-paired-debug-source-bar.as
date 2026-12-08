// Copyright (c) 2026 bhgv
// EN: Render source filenames and backward/forward controls above the editor.
// RU: Рисовать имена исходников и кнопки истории над редактором.


// EN: Draw the history arrows and the visible portion of the source tab strip.
// RU: Рисовать стрелки истории и видимый участок полосы вкладок.
paintDesktopDebugTabs = function(draft) {
    var pane = draft.pane;
    var group = draft.debugGroup;
    if (!!pane * !!group) {
        var width = pane._hitWidth;
        var strip = pane.createEmptyMovieClip("debugTabs", 8);
        strip._x = 5;
        strip._y = 26;
        strip._hitWidth = width - 10;
        strip._hitHeight = 22;
        var fill = _root.paintDesktopSVGRect(strip, 0, 0, width - 10, 22, 15395566);
        var back = _root.paintDesktopSVGSceneButton(strip, 1, "←", [0, 0, 24, 21], false);
        var forward = _root.paintDesktopSVGSceneButton(strip, 2, "→", [25, 0, 24, 21], false);
        back._alpha = 40 + 60 * !!group.cursor;
        forward._alpha = 40 + 60 * !!Math.max(0, group.history.length - group.cursor - 1);
        var room = Math.max(1, width - 98);
        var count = Math.max(1, Math.min(group.tabs.length, Math.floor(room / 130)));
        var cell = Math.floor(room / count);
        group.tabPage = count;
        group.first = Math.max(0, Math.min(group.first, group.tabs.length - count));
        var at = 0;
        while (Math.max(0, count - at)) {
            var tab = group.tabs[group.first + at];
            var title = _root.desktopDebugTabName(group, tab);
            if (!!group.stopped * !(group.stopped[0] - tab[0])) {
                title = "▶ " + title;
            }
            var item = _root.paintDesktopSVGSceneButton(strip, 5 + at, title,
                [52 + at * cell, 0, cell - 1, 21], !(draft.tab[0] - tab[0]));
            at = at + 1;
        }
        if (Math.max(0, group.tabs.length - count)) {
            var prior = _root.paintDesktopSVGSceneButton(strip, 3, "‹", [width - 43, 0, 15, 21], false);
            var next = _root.paintDesktopSVGSceneButton(strip, 4, "›", [width - 26, 0, 15, 21], false);
            prior._alpha = 40 + 60 * !!group.first;
            next._alpha = 40 + 60 * !!Math.max(0, group.tabs.length - count - group.first);
        }
    }
};


// EN: Handle one history, tab-strip or file button without moving the editor caret.
// RU: Обработать историю, прокрутку вкладок или выбор файла без сдвига каретки.
pressDesktopDebugTab = function(draft, button) {
    var group = draft.debugGroup;
    if (!(button - 1) + !(button - 2)) {
        var moved = _root.stepDesktopDebugVisit(group, 2 * !(button - 2) - 1);
    }
    if (!(button - 3) + !(button - 4)) {
        group.first = group.first + 2 * !(button - 4) - 1;
        var bar = _root.paintDesktopDebugTabs(draft);
        var shown = _root.presentDesktopEditor(draft.pane);
    }
    if (Math.max(0, button - 4)) {
        var tab = group.tabs[group.first + button - 5];
        if (tab) {
            var shown = _root.visitDesktopDebugTab(group, tab, 0, 0, true);
        }
    }
};
