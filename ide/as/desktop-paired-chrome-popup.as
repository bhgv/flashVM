// Copyright (c) 2026 bhgv
// EN: Present the shelf and popups from copied ActionScript layout.
// RU: Показывать полку и меню по скопированной раскладке ActionScript.

// EN: Reposition one retained popup. Rebuild only after its rows or dimensions change.
// RU: Переместить сохранённое меню. Пересобрать при смене строк или размеров.
showDesktopPopup = function(menu, open, body) {
    var labels = "";
    if (body[6]) {
        labels = desktopRecentLabels;
    }
    var key = open + ":" + body[2] + ":" + body[3] + ":" + body[5] + ":" + labels;
    var drawer = menu.localMenu;
    var earlier = "";
    if (drawer) {
        earlier = drawer.layoutKey;
    }
    if (Math.abs(earlier.length - key.length) + !!earlier.indexOf(key)) {
        drawer = menu.createEmptyMovieClip("localMenu", 1);
        drawer.layoutKey = key;
        var rows = _root.buildDesktopPopup(drawer, open, body, labels);
    }
    drawer._x = body[0];
    drawer._y = body[1];
    drawer.pointerTail._y = body[4] + 5 - body[1];
    drawer._visible = true;
};


// EN: Compose one new popup at local origin, preserving hit IDs and direct children.
// RU: Собрать меню в локальных координатах, сохранив ID и непосредственных детей.
buildDesktopPopup = function(drawer, open, body, labels) {
    var plate = _root.drawDesktopChromeItem(drawer, 1, 55, [0, 0, body[2], body[3]], 2, "", false);
    drawer.pointerTail = _root.drawDesktopChromeItem(drawer, 2, 71, [body[2] - 1, 0, 12, 16], 3, "", false);
    var rows = desktopMenuRows[open];
    var step = 49 + 59 * !(open - 6);
    var row = 0;
    while (Math.max(0, rows.length - row)) {
        var line = Math.floor(row / body[5]);
        var column = row - line * body[5];
        var button = _root.drawDesktopChromeItem(drawer, 3 + row, 72 + row,
            [8 + step * column, 8 + 32 * line, step - 5, 27], 1, rows[row], false);
        row = row + 1;
    }
    if (labels) {
        var label = _root.drawDesktopChromeItem(drawer, 19, 88, [8,
            body[3] - body[6], body[2] - 16, body[6] - 4], 0, labels, false);
    }
};
