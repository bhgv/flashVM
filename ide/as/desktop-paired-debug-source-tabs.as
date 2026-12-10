// Copyright (c) 2026 bhgv
// EN: Keep one source tab stack and a browser-style visit history per debug target.
// RU: Вести одну стопку вкладок и историю просмотра на отлаживаемую цель.


// EN: Preserve the owner and window geometry while switching source readers.
// RU: Хранить владельца и геометрию окна при смене исходника.
makeDesktopDebugTabs = function(owner, remote) {
    var group = [];
    group.owner = owner;
    group.remote = remote;
    group.tabs = [];
    group.names = [];
    group.history = [];
    group.cursor = 0 - 1;
    group.first = 0;
    var wide = Math.min(640, desktopFrontWidth - 8);
    var high = Math.min(340, desktopFrontHeight - 8);
    var point = _root.placeNewDesktopFloating(owner.pane, 94, 56, wide, high);
    group.geometry = [point[0], point[1], wide, high, false, false];
    return group;
};


// EN: Intern an exact unit or resolved source path and keep its filename for the tab.
// RU: Хранить точную единицу или разрешённый путь и имя файла для вкладки.
desktopDebugTab = function(group, unit, path, language) {
    var key = "source:" + path;
    if (unit) {
        key = "unit:" + unit;
    }
    var tab = group.names[key];
    if (!tab) {
        var name = path.substr(path.lastIndexOf("/") + 1);
        tab = [group.tabs.length, unit, path, name, language];
        group.names[key] = tab;
        var added = group.tabs.push(tab);
    }
    return tab;
};


// EN: Use a parent component only when two open sources share a basename.
// RU: Добавлять имя каталога, только когда имена открытых файлов совпадают.
desktopDebugTabName = function(group, tab) {
    var at = 0;
    var duplicates = 0;
    while (at < group.tabs.length) {
        var name = group.tabs[at][3];
        if (name == tab[3]) {
            duplicates = duplicates + 1;
        }
        at = at + 1;
    }
    var title = tab[3];
    if (duplicates > 1) {
        var path = tab[2];
        var parent = path.lastIndexOf("/");
        if (parent > 0) {
            title = path.substr(path.lastIndexOf("/", parent - 1) + 1);
        }
    }
    return title;
};


// EN: Save the current view against both this visit and the source's last viewport.
// RU: Сохранить текущий вид в записи просмотра и в последнем виде исходника.
saveDesktopDebugVisit = function(group) {
    var draft = group.active;
    if (draft) {
        group.geometry = [draft.x, draft.y, draft.width, draft.height, draft.maximized, draft.maxRect];
        group.shelfWidth = draft.codeShelfPreferred;
        var frame = draft.frame;
        if (frame && draft.debugText) {
            var position = [draft.debugText.scalarCount(0, frame[5][5]),
                draft.debugText.scalarCount(0, frame[5][4]), frame[7], draft.pane.body.hscroll];
            draft.tab.position = position;
            group.history[group.cursor][1] = position;
        }
    }
};


// EN: Select a tab and append a visit only when opening a different source.
// RU: Выбрать вкладку и добавить запись только при переходе в другой исходник.
visitDesktopDebugTab = function(group, tab, line, column, focus) {
    var active = group.active;
    var current = group.history[group.cursor];
    if (!current || current[0][0] != tab[0]) {
        var saved = _root.saveDesktopDebugVisit(group);
        var cut = group.cursor + 1;
        group.history = group.history.slice(Math.max(0, cut - 127), cut);
        var added = group.history.push([tab, tab.position]);
        group.cursor = group.history.length - 1;
    } else {
        if (!line) {
            var saved = _root.saveDesktopDebugVisit(group);
        }
    }
    var shown = _root.showDesktopDebugTab(group, group.history[group.cursor], line, column, focus);
    return shown;
};


// EN: Walk the recorded visits without adding a visit or changing the VM's stop.
// RU: Пройти историю без новой записи и без изменения остановки VM.
stepDesktopDebugVisit = function(group, direction) {
    var target = group.cursor + direction;
    if (target >= 0 && target < group.history.length) {
        var saved = _root.saveDesktopDebugVisit(group);
        group.cursor = target;
        var shown = _root.showDesktopDebugTab(group, group.history[target], 0, 0, true);
    }
};


// EN: Update the execution marker separately from the visible tab and its caret.
// RU: Обновить метку исполнения отдельно от выбранной вкладки и её каретки.
desktopDebugStopTab = function(group, tab, line) {
    group.stopped = tab;
    group.line = line;
    var draft = group.active;
    if (draft) {
        draft.executionLine = 0;
        if (tab && draft.tab[0] == tab[0]) {
            draft.executionLine = line;
        }
        var marks = _root.paintDesktopBreakpoints(draft);
        var bar = _root.paintDesktopDebugTabs(draft);
        var shown = _root.presentDesktopEditor(draft.pane);
    }
};
