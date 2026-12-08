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
        if (editor.codeShelfPreferred) {
            width = Math.max(65, Math.min(editor.codeShelfPreferred, pane._hitWidth - 114));
        }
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
    if (width && changed) {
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
    if (shelf && !width) {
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
    var debug = !!editor.debugSource;
    if (debug) {
        editor.codeTab = 0;
    }
    if (body && width && editor.language) {
        var height = Math.max(0, Math.min(body._height, pane._hitHeight - body._y - 4));
        var shelf = pane.createEmptyMovieClip("codeShelf", 17);
        shelf._x = 4;
        shelf._y = body._y;
        shelf._hitWidth = width;
        shelf._hitHeight = height;
        var background = _root.paintDesktopSVGRect(shelf, 0, 0, width - 2, height, 15395566);
        var tabs = shelf.createEmptyMovieClip("tabs", 1);
        var tabWidth = width - 22;
        if (debug) {
            var label = _root.paintDesktopSVGSceneButton(tabs, 1, "Tags", [0, 0, tabWidth - 2, 20], true);
        } else {
            var tabsShown = _root.paintDesktopCodeTabs(tabs, tabWidth, editor.codeTab);
        }
        var list = shelf.createEmptyMovieClip("rows", 2);
        var search = _root.paintDesktopShelfSearch(editor, shelf, width, height);
        var splitter = _root.paintDesktopSVGRect(shelf, width - 4, 0, 3, height, 10265752);
        list._y = 23 + search;
        var rows = editor.codeRows;
        if (!rows) {
            if (editor.codeTab) {
                rows = _root.desktopCodeLibraryRows(editor);
            } else {
                rows = _root.desktopCodeTreeRows(editor);
            }
            editor.codeRows = rows;
        }
        var count = Math.max(0, Math.floor((height - list._y - 1) / 17));
        editor.codePage = Math.max(1, count);
        editor.codeTop = Math.max(0, Math.min(editor.codeTop, rows.length - count));
        var i = 0;
        while (i < count && editor.codeTop + i < rows.length) {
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
