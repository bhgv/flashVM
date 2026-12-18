// Copyright (c) 2026 bhgv
// EN: Draw one visible code shelf row.
// RU: Нарисовать одну видимую строку полки кода.


// EN: Use a tinted, noninteractive row to separate related declarations.
// RU: Отделять связанные объявления цветной строкой без команд.
paintDesktopLibraryHeading = function(list, row, at, width) {
    var cell = list.createEmptyMovieClip("row" + at, at + 1);
    cell._y = at * 17;
    cell._hitWidth = width;
    cell._hitHeight = 17;
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 17, 13883349);
    var start = 6 + Math.min(3, row[2]) * 8;
    var label = _root.desktopCodeText(cell, "heading", 1, start, 0, width - start, 17, 2442964);
    label.text = row[5];
};


// EN: Show the tree relationship, name, category color and authored line number.
// RU: Показать положение в дереве, имя, цвет категории и номер строки исходника.
paintDesktopCodeTreeRow = function(list, row, at, width, library, selected) {
    var cell = list.createEmptyMovieClip("row" + at, at + 1);
    cell._y = at * 17;
    cell._hitWidth = width;
    cell._hitHeight = 17;
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 17, 15395566 - selected * 1051693);
    var depth = Math.min(3, row[2]);
    var start = 2 + depth * 8;
    if (row[3]) {
        var arrow = _root.desktopCodeText(cell, "arrow", 1, start, 0, 12, 17, 4738905);
        arrow.text = "+";
        if (row[4]) {
            arrow.text = "−";
        }
    }
    var lineWidth = 31 * !library;
    var label = _root.desktopCodeText(cell, "label", 2, start + 11, 0,
        width - start - 11 - lineWidth, 17, _root.desktopCodeKindColor(row[0][1]));
    var spelling = row[0][0];
    if (library * !row[2] * !!row[0][2]) {
        spelling = row[0][5];
    }
    label.text = spelling;
    if (!library) {
        var line = _root.desktopCodeText(cell, "line", 3, width - lineWidth, 0, lineWidth, 17, 6579326);
        line.text = row[0][3].toString();
    }
};
