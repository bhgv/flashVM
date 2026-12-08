// Copyright (c) 2026 bhgv
// EN: Present a context menu for a copied Watch row.
// RU: Показывать контекстное меню скопированной строки Watch.


// EN: Anchor commands in the current Watch surface, above the rows.
// RU: Расположить команды поверх строк на текущей поверхности Watch.
paintDesktopWatchMenu = function(watch, canvas) {
    var menu = watch.menu;
    if (menu) {
        var clip = canvas.createEmptyMovieClip("rowMenu", 7);
        var width = Math.min(148, canvas._hitWidth);
        var height = Math.max(12, Math.min(22, Math.floor(canvas._hitHeight / menu[1].length)));
        clip._x = Math.max(0, Math.min(canvas._hitWidth - width, menu[2]));
        clip._y = Math.max(0, Math.min(canvas._hitHeight - height * menu[1].length, menu[3]));
        var index = 0;
        while (index < menu[1].length) {
            var button = _root.paintDesktopSVGSceneButton(clip, index + 1, menu[1][index],
                [0, index * height, width, height], false);
            index = index + 1;
        }
    }
};


// EN: Find the currently visible row under the native event.
// RU: Найти видимую строку под координатами нативного события.
desktopWatchHitRow = function(watch, canvas, x, y) {
    var depth = canvas.rows.getChildDepthAtPoint(x, y);
    var row = false;
    if (watch.mode == 2) {
        var hit = _root.desktopWatchDisplayHit(canvas, x, y);
        if (hit[0]) {
            row = hit[0][1][Math.max(0, hit[1] - 1)];
        }
    } else {
        if (depth) {
            row = watch.rows[watch.top + depth - 1];
        }
    }
    return row;
};


// EN: Open contextual commands for this row and leave the watched value unchanged.
// RU: Открыть команды для строки без изменения наблюдаемого значения.
openDesktopWatchRowMenu = function(watch, canvas, x, y) {
    var row = _root.desktopWatchHitRow(watch, canvas, x, y);
    watch.menu = false;
    if (row) {
        var labels = _root.desktopWatchRowActions(watch, row);
        if (labels.length) {
            var point = _root.desktopCodeLocal(canvas, x, y);
            watch.menu = [row, labels, point.x, point.y];
        }
    }
};


// EN: Choose an action or dismiss the menu; return whether a button was found.
// RU: Выбрать команду либо закрыть меню, вернуть признак найденной кнопки.
chooseDesktopWatchMenu = function(watch, canvas, x, y) {
    var menu = watch.menu;
    var hit = canvas.rowMenu.getChildDepthAtPoint(x, y);
    watch.menu = false;
    if (hit) {
        var applied = _root.applyDesktopWatchRowAction(watch, menu[0], menu[1][hit - 1], canvas);
    }
    return !!hit;
};
