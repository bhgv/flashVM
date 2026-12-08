// Copyright (c) 2026 bhgv
// EN: Render source filenames and backward/forward controls above the editor.
// RU: Рисовать имена исходников и кнопки истории над редактором.


// EN: Draw the history arrows and the visible portion of the source tab strip.
// RU: Рисовать стрелки истории и видимый участок полосы вкладок.
paintDesktopDebugTabs = function(draft) {
    var pane = draft.pane;
    var group = draft.debugGroup;
    if (pane && group) {
        var width = pane._hitWidth;
        var strip = pane.createEmptyMovieClip("debugTabs", 8);
        strip._x = 5;
        strip._y = 26;
        strip._hitWidth = width - 10;
        strip._hitHeight = 22;
        var fill = _root.paintDesktopSVGRect(strip, 0, 0, width - 10, 22, 15395566);
        var back = _root.paintDesktopSVGSceneButton(strip, 1, "←", [0, 0, 24, 21], false);
        var forward = _root.paintDesktopSVGSceneButton(strip, 2, "→", [25, 0, 24, 21], false);
        back._alpha = _root.desktopDebugArrowAlpha(group.cursor > 0);
        forward._alpha = _root.desktopDebugArrowAlpha(group.cursor + 1 < group.history.length);
        var room = Math.max(1, width - 98);
        var count = Math.max(1, Math.min(group.tabs.length, Math.floor(room / 130)));
        var cell = Math.floor(room / count);
        group.tabPage = count;
        group.first = Math.max(0, Math.min(group.first, group.tabs.length - count));
        var at = 0;
        while (at < count) {
            var tab = group.tabs[group.first + at];
            var title = _root.desktopDebugTabName(group, tab);
            if (group.stopped && group.stopped[0] == tab[0]) {
                title = "▶ " + title;
            }
            var item = _root.paintDesktopSVGSceneButton(strip, 5 + at, title,
                [52 + at * cell, 0, cell - 1, 21], draft.tab[0] == tab[0]);
            at = at + 1;
        }
        if (group.tabs.length > count) {
            var prior = _root.paintDesktopSVGSceneButton(strip, 3, "‹", [width - 43, 0, 15, 21], false);
            var next = _root.paintDesktopSVGSceneButton(strip, 4, "›", [width - 26, 0, 15, 21], false);
            prior._alpha = _root.desktopDebugArrowAlpha(group.first > 0);
            next._alpha = _root.desktopDebugArrowAlpha(group.first + count < group.tabs.length);
        }
    }
};


// EN: Distinguish an enabled history or tab-strip arrow from a disabled one.
// RU: Отличать доступную стрелку истории или вкладок от недоступной.
desktopDebugArrowAlpha = function(enabled) {
    var alpha = 40;
    if (enabled) {
        alpha = 100;
    }
    return alpha;
};


// EN: Handle one history, tab-strip or file button without moving the editor caret.
// RU: Обработать историю, прокрутку вкладок или выбор файла без сдвига каретки.
pressDesktopDebugTab = function(draft, button) {
    var group = draft.debugGroup;
    if (button == 1) {
        var moved = _root.stepDesktopDebugVisit(group, 0 - 1);
    }
    if (button == 2) {
        var moved = _root.stepDesktopDebugVisit(group, 1);
    }
    if (button == 3 || button == 4) {
        if (button == 3) {
            group.first = group.first - 1;
        } else {
            group.first = group.first + 1;
        }
        var bar = _root.paintDesktopDebugTabs(draft);
        var shown = _root.presentDesktopEditor(draft.pane);
    }
    if (button > 4) {
        var tab = group.tabs[group.first + button - 5];
        if (tab) {
            var shown = _root.visitDesktopDebugTab(group, tab, 0, 0, true);
        }
    }
};


// EN: Resolve the selected visible row even if the click is past the source text.
// RU: Найти выбранную видимую строку, даже если нажатие правее текста.
desktopDebugHitLine = function(editor, x, y) {
    var pane = editor.pane;
    var gutter = pane.lineNumbers;
    var point = _root.desktopCodeLocal(pane, x, y);
    point.x = gutter._x + gutter._width - 3;
    var mapped = pane.localToGlobal(point);
    var near = pane.getTextScalarAtPoint(3, point.x, point.y);
    var line = 0;
    if (near >= 0) {
        var rows = gutter.text.split("\n");
        var at = gutter.text.substr(0, near).split("\n").length - 1;
        line = rows[at] * 1;
    } else {
        var scalar = pane.getTextScalarAtPoint(2, x, y);
        if (scalar >= 0) {
            var text = editor.frame[2];
            line = (editor.frame[7] | 0) + text.substr(0, text.scalarOffset(scalar)).split("\n").length - 1;
        }
    }
    return line;
};
