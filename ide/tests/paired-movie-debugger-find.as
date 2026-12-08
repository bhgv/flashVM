// Copyright (c) 2026 bhgv
// EN: Verify caret-driven Watch selection and suggestions in the real pane.
// RU: Проверить выбор Watch по каретке и подсказки в настоящей панели.


// EN: Type a qualified field name into the rendered finder and choose its matching path.
// RU: Ввести полное имя поля в нарисованный поиск и выбрать соответствующий путь.
pairedMovieWatchFinder = function(watch, draft) {
    var path = _root.desktopDebugWordPath(watch, ["total", "", draft.frame[5][4]]);
    var ready = path && watch.selected == path && watch.search && watch.search.clip;
    var passed = false;
    if (ready) {
        var search = watch.search;
        var point = [];
        point.x = 12;
        point.y = 8;
        var converted = search.clip.localToGlobal(point);
        var opened = _root.pressDesktopSymbolSearch(search, point.x, point.y);
        var typed = _root.handleDesktopSymbolSearchKey(4, 0, 0, "payload.count", false);
        var index = 0;
        while (index < search.rows.length && search.rows[index][1] != watch.scopeTestPath) {
            index = index + 1;
        }
        if (opened && typed && index < search.rows.length) {
            search.at = index;
            var chosen = _root.handleDesktopSymbolSearchKey(1, 13, 1, "", false);
            passed = chosen && watch.selected == watch.scopeTestPath && watch.mode == 0;
        }
    }
    return passed;
};


// EN: Drag the drawn shelf splitter in the ordinary editable source pane.
// RU: Перетащить видимую границу полки в обычном редактируемом исходнике.
pairedMovieResizeShelf = function(edit) {
    var shelf = edit.pane.codeShelf;
    var width = edit.codeShelfWidth;
    var point = [];
    point.x = width - 2;
    point.y = 12;
    var converted = shelf.localToGlobal(point);
    var captured = _root.routeDesktopShelfResize(edit, 2, 1, 2, point.x, point.y);
    var moved = _root.routeDesktopShelfResize(false, 2, 1, 3, point.x + 37, point.y);
    var icon = edit.codeFinder.icon;
    var point = [];
    point.x = 8;
    point.y = 8;
    var mapped = icon.localToGlobal(point);
    var compact = edit.pane.codeShelf.rows._y == 23;
    var opened = _root.pressDesktopSymbolSearch(edit.codeFinder, point.x, point.y);
    var expanded = edit.pane.codeShelf.rows._y > 23;
    var closed = _root.pressDesktopSymbolSearch(edit.codeFinder, point.x, point.y);
    return captured && moved && edit.codeShelfWidth > width && compact && opened && expanded && closed &&
        edit.pane.codeShelf.rows._y == 23;
};
