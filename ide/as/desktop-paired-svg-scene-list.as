// Copyright (c) 2026 bhgv
// EN: Paint and scroll the visible rows of the Scene palette's lists.
// RU: Рисовать и прокручивать видимые строки списков палитры Scene.

desktopSVGSceneRowTop = 42;      // EN/RU: First row below the header / первая строка под заголовком.
desktopSVGSceneRowHeight = 22;   // EN/RU: Row height in palette pixels / высота строки в пикселях.
desktopSVGSceneLibraryID = 1280; // EN/RU: Add the stable asset slot / прибавить номер ресурса.
desktopSVGSceneVisibleID = 1230; // EN/RU: Add the layer index / прибавить индекс слоя.
desktopSVGSceneLockID = 1240;    // EN/RU: Add the layer index / прибавить индекс слоя.
desktopSVGSceneLayoutID = 1250;  // EN/RU: Switch frame list and grid / переключить список и сетку.
desktopSVGSceneUpID = 1251;      // EN/RU: Scroll the displayed list up / прокрутить список вверх.
desktopSVGSceneDownID = 1252;    // EN/RU: Scroll the displayed list down / прокрутить список вниз.


// EN: Return the row count and selected row for the active tab and its current projection.
// RU: Вернуть число строк и выбранную строку активной вкладки по текущему снимку.
desktopSVGSceneList = function(editor, view) {
    var list = false;
    if (editor.sceneTab == 1) {
        list = [view[2].length, view[2].length - 1 - view[1]];
    }
    if (editor.sceneTab == 2 && !editor.timelineGridMode) {
        list = [120, view[0] - 1];
    }
    if (editor.sceneTab == 3) {
        list = [view[3].length, _root.desktopSVGLibraryIndex(editor, view[3])];
    }
    return list;
};


// EN: Reveal a changed selection, then clamp the visible slice to the copied list bounds.
// RU: Показать новый выбор и ограничить видимую часть границами скопированного списка.
fitDesktopSVGSceneList = function(editor, view, list, height) {
    var palette = editor.scenePalette;
    palette.listCount = list[0];
    var capacity = Math.floor((height - 152) / desktopSVGSceneRowHeight);
    palette.listRows = Math.max(1, Math.min(Math.min(8, capacity), palette.listCount));
    var tab = editor.sceneTab;
    var top = editor.sceneListTop[tab];
    var selection = tab + "|" + view[12] + "|" + list[1];
    if (selection != palette.listSelection) {
        top = Math.min(list[1], Math.max(top, list[1] - palette.listRows + 1));
        palette.listSelection = selection;
    }
    editor.sceneListTop[tab] = Math.max(0, Math.min(top, palette.listCount - palette.listRows));
    return desktopSVGSceneRowTop + palette.listRows * desktopSVGSceneRowHeight;
};


// EN: Scroll the copied view by delta rows and report whether it moved.
// RU: Прокрутить скопированный список на delta строк и сообщить о перемещении.
scrollDesktopSVGSceneList = function(editor, delta) {
    var palette = editor.scenePalette;
    var tab = editor.sceneTab;
    var top = editor.sceneListTop[tab];
    var next = Math.max(0, Math.min(palette.listCount - palette.listRows, top + delta));
    editor.sceneListTop[tab] = next;
    return next != top;
};


// EN: Draw one clipped single-line label in the palette owner's clip.
// RU: Нарисовать обрезаемую однострочную подпись в клипе владельца палитры.
paintDesktopSVGListText = function(parent, depth, label, x, width, color) {
    var text = _root.desktopCodeText(parent, "listText" + depth, depth, x, 2, width, 19, color);
    text.text = label;
    return text;
};


// EN: Draw column labels and show paging controls when the full list takes more rows.
// RU: Нарисовать названия столбцов и кнопки прокрутки, если список целиком не помещается.
paintDesktopSVGListHeader = function(editor, panel, width, labels, columns) {
    var header = panel.createEmptyMovieClip("listHeader", 1220);
    header._y = 20;
    var rule = _root.paintDesktopSVGRect(header, 0, 20, width - 2, 1, 8619924);
    var palette = editor.scenePalette;
    var limit = width - 2;
    if (palette.listCount > palette.listRows) {
        limit = width - 42;
        var up = _root.paintDesktopSVGSceneButton(panel, desktopSVGSceneUpID, "↑", [limit, 21, 21, 19], false);
        var down = _root.paintDesktopSVGSceneButton(panel, desktopSVGSceneDownID, "↓", [limit + 21, 21, 21, 19], false);
    }
    var index = 0;
    while (index < labels.length) {
        var left = columns[index];
        var right = limit;
        if (index + 1 < columns.length) {
            right = Math.min(limit, columns[index + 1]);
        }
        var text = _root.paintDesktopSVGListText(header, index + 1, labels[index], left + 6, right - left - 8, 2504237);
        index = index + 1;
    }
};


// EN: Create one selectable row. Its integer depth is the input command ID.
// RU: Создать выбираемую строку. Её целая глубина служит ID команды ввода.
paintDesktopSVGListRow = function(panel, id, row, width, selected) {
    var item = panel.createEmptyMovieClip("listRow" + id, id);
    item._desktopIdentity = "" + id;
    item._y = desktopSVGSceneRowTop + row * desktopSVGSceneRowHeight;
    item._hitWidth = width - 2;
    item._hitHeight = desktopSVGSceneRowHeight - 1;
    var color = 15659502;
    if (row % 2) {
        color = 14805222;
    }
    if (selected) {
        color = 12441576;
    }
    var paper = _root.paintDesktopSVGRect(item, 0, 0, item._hitWidth, item._hitHeight, color);
    if (selected) {
        var bar = _root.paintDesktopSVGRect(item, 0, 0, 3, item._hitHeight, 2970536);
    }
    return item;
};
