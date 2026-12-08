// Copyright (c) 2026 bhgv
// EN: Render one Watch row and its distinct value and selection colors.
// RU: Рисовать строку Watch и различные цвета изменения и выбора.


// EN: Paint one role-colored row and its selected reference or pinned state.
// RU: Нарисовать строку с цветом типа, выбранной ссылкой и закреплением.
desktopWatchRow = function(list, row, watch, index, width) {
    var field = row[0];
    var cell = list.createEmptyMovieClip("row" + index, index + 1);
    cell._y = index * 18;
    cell._hitWidth = width;
    cell._hitHeight = 18;
    var background = 15660527 - (index % 2) * 263172;
    if (row[1] && row[1] == watch.selected) {
        background = background - 1051693;
    }
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 18, background);
    if (watch.changed[row[1]]) {
        var changed = _root.paintDesktopSVGRect(cell, 0, 0, 3, 18, 12338948);
    }
    var x = 4 + Math.min(7, row[2]) * 12;
    var caption = field[3];
    if (row[6]) {
        caption = row[6] + "  " + caption;
    }
    if (row[3]) {
        var marker = _root.desktopCodeText(cell, "branch", 2, x, 0, 12, 17, 3949840);
        marker.text = "+";
        if (row[4]) {
            marker.text = "-";
        }
    }
    var scope = watch.paths[row[1]][2];
    var value = _root.desktopWatchValue(field, watch.formats[scope + "/" + row[1]]);
    if (row[5]) {
        value = value + "  cycle";
    }
    var split = Math.max(90, Math.floor(width * 53 / 100));
    var name = _root.desktopCodeText(cell, "name", 3, x + 12, 0, split - x - 12, 17, 2110501);
    name.text = caption;
    var valueColor = 2057612;
    if (watch.changed[row[1]]) {
        valueColor = 9832756;
    }
    var detail = _root.desktopCodeText(cell, "detail", 4, split, 0, width - split - 29, 17, valueColor);
    detail.text = value;
    if (row[1] && field[2]) {
        var pin = _root.desktopCodeText(cell, "pin", 5, width - 25, 0, 25, 17, 7292447);
        pin.text = "+";
        if (_root.desktopWatchIsPinned(watch, row[1])) {
            pin.text = "×";
        }
    }
};
