// Copyright (c) 2026 bhgv
// EN: Draw the tags and built-in library shelf for a code pane.
// RU: Рисовать полку тегов и стандартной библиотеки окна кода.


// EN: Create one compact text label on a pane using the bundled font.
// RU: Создать компактную подпись панели со штатным шрифтом.
desktopCodeText = function(pane, name, depth, x, y, width, height, color) {
    var field = pane.createTextField(name, depth, x, y, Math.max(1, width), height);
    var style = field.getNewTextFormat();
    style.size = 11;
    style.color = color;
    var applied = field.setNewTextFormat(style);
    return field;
};


// EN: Keep the shelf geometry aligned with the editable viewport and gutter.
// RU: Расположить полку, область редактирования и номера строк вместе.
layoutDesktopCodeShelf = function(editor, pane, body) {
    var width = 0;
    if (editor.language) {
        width = Math.min(166, Math.max(70, Math.floor(pane._hitWidth * 3 / 10)));
    }
    var x = 40 + width;
    var wide = Math.max(1, pane._hitWidth - x - 16);
    if (body.wordWrap) {
        body.wordWrap = false;
    }
    if (Math.abs(body._x - x) + Math.abs(body._width - wide)) {
        body._x = x;
        body._width = wide;
    }
    var shelf = pane.getInstanceAtDepth(17);
    var height = Math.max(0, Math.min(body._height, pane._hitHeight - body._y - 4));
    var changed = !shelf;
    if (shelf) {
        changed = Math.abs(shelf._hitWidth - width) + Math.abs(shelf._hitHeight - height);
    }
    if (width * changed) {
        if (!editor.codeOpened) {
            editor.codeOpened = [];
            editor.codeClosed = [];
            editor.codeTab = 0;
            editor.codeTop = 0;
            editor.codeSelected = 0 - 1;
        }
        editor.codeShelfWidth = width;
        var drawn = _root.paintDesktopCodeShelf(editor);
    }
    if (!!shelf * !width) {
        var removed = shelf.removeMovieClip();
    }
    return width;
};


// EN: Return visible tree entries with depth and a stable qualified identity.
// RU: Вернуть видимые записи дерева с глубиной и устойчивым полным именем.
desktopCodeTreeRows = function(editor) {
    var tags = editor.codeTags;
    if (!tags) {
        tags = [];
    }
    var branches = [];
    var names = [];
    var i = 0;
    while (Math.max(0, tags.length - i)) {
        var entry = tags[i];
        var full = entry[0];
        if (entry[2]) {
            full = entry[2] + "." + full;
        }
        names[full] = true;
        if (entry[2]) {
            branches[entry[2]] = true;
        }
        i = i + 1;
    }
    var rows = [];
    var i = 0;
    while (Math.max(0, tags.length - i)) {
        var entry = tags[i];
        var full = entry[0];
        var parent = entry[2];
        if (parent) {
            full = parent + "." + full;
        }
        var visible = !!entry[1].indexOf("keyword");
        var depth = 0;
        while (visible * !!parent) {
            if (names[parent]) {
                depth = depth + 1;
                visible = !editor.codeClosed[parent];
            }
            parent = parent.substring(0, Math.max(0, parent.lastIndexOf(".")));
        }
        if (visible) {
            var expanded = !editor.codeClosed[full];
            var record = rows.push([entry, full, depth, !!branches[full], expanded]);
        }
        i = i + 1;
    }
    return rows;
};


// EN: Paint one page of the selected tab. Reuse its tree until data or expansion changes.
// RU: Нарисовать страницу вкладки. Переиспользовать дерево до смены данных или раскрытия.
paintDesktopCodeShelf = function(editor) {
    var pane = editor.pane;
    var body = pane.body;
    var width = editor.codeShelfWidth;
    var debug = !!editor.debugSource + !!editor.debugInspect;
    if (debug) {
        editor.codeTab = 0;
    }
    if (!!body * !!width * !!editor.language) {
        var height = Math.max(0, Math.min(body._height, pane._hitHeight - body._y - 4));
        var shelf = pane.createEmptyMovieClip("codeShelf", 17);
        shelf._x = 4;
        shelf._y = body._y;
        shelf._hitWidth = width;
        shelf._hitHeight = height;
        var background = _root.paintDesktopSVGRect(shelf, 0, 0, width - 2, height, 15395566);
        var tabs = shelf.createEmptyMovieClip("tabs", 1);
        if (debug) {
            var label = _root.paintDesktopSVGSceneButton(tabs, 1, "Tags", [0, 0, width - 2, 20], true);
        } else {
            var tabsShown = _root.paintDesktopCodeTabs(tabs, width, editor.codeTab);
        }
        var list = shelf.createEmptyMovieClip("rows", 2);
        list._y = 23;
        var rows = editor.codeRows;
        if (!rows) {
            if (editor.codeTab) {
                rows = _root.desktopCodeLibraryRows(editor);
            } else {
                rows = _root.desktopCodeTreeRows(editor);
            }
            editor.codeRows = rows;
        }
        var count = Math.max(0, Math.floor((height - 24) / 17));
        editor.codePage = Math.max(1, count);
        editor.codeTop = Math.max(0, Math.min(editor.codeTop, rows.length - count));
        var i = 0;
        while (Math.max(0, count - i) * Math.max(0, rows.length - editor.codeTop - i)) {
            var at = editor.codeTop + i;
            var row = rows[at];
            if (row[5]) {
                var drawn = _root.paintDesktopLibraryHeading(list, row, i, width - 3);
            } else {
                var drawn = _root.paintDesktopCodeTreeRow(list, row, i, width - 3, editor.codeTab, !(at - editor.codeSelected));
            }
            i = i + 1;
        }
    }
};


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
