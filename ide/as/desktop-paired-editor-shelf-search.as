// Copyright (c) 2026 bhgv
// EN: Search tags and resize the editor shelf through ordinary pointer offers.
// RU: Искать теги и менять ширину полки штатными событиями указателя.

desktopShelfResize = false; // Source window owning the splitter drag / окно захвата.


// EN: Jump within the same source revision the search indexed.
// RU: Перейти в пределах ревизии исходника, по которой построен поиск.
chooseDesktopShelfSymbol = function(editor, tag) {
    if (editor.codeTagRevision == editor.frame[6]) {
        var queued = _root.queueDesktopEditorJob(editor, ["tagJump", editor.codeTagRevision, tag[4]], false);
    }
};


// EN: Build the searchable tag labels and preserve the query across repaints.
// RU: Собрать подписи тегов и сохранить запрос при перерисовке.
paintDesktopShelfSearch = function(editor, shelf, width, height) {
    var search = editor.codeFinder;
    if (!search) {
        search = _root.makeDesktopSymbolSearch(editor, [], _root.updateDesktopCodeShelf, _root.chooseDesktopShelfSymbol);
        editor.codeFinder = search;
    }
    if (search.tags !== editor.codeTags) {
        search.entries = [];
        search.tags = editor.codeTags;
        var at = 0;
        while (at < editor.codeTags.length) {
            var tag = editor.codeTags[at];
            var label = tag[0];
            if (tag[2]) {
                label = tag[2] + "." + label;
            }
            if (tag[1] != "keyword") {
                var added = search.entries.push([label, tag]);
            }
            at = at + 1;
        }
    }
    var icon = _root.paintDesktopSearchIcon(search, shelf, 4, width - 22, 0);
    return _root.paintDesktopSymbolSearch(search, shelf, 3, width - 5, 2, height - 3, "", true);
};


// EN: Capture the visible splitter until release, even outside the original pane.
// RU: Захватить видимую границу полки до отпускания, в том числе за пределами окна.
routeDesktopShelfResize = function(editor, kind, button, phase, x, y) {
    var drag = desktopShelfResize;
    if (drag && drag.closed) {
        desktopShelfResize = false;
        drag = false;
    }
    var handled = false;
    if (drag && kind == 2 && phase != 2) {
        var point = _root.desktopCodeLocal(drag.pane, x, y);
        drag.codeShelfPreferred = point.x - 4;
        var layout = _root.paintDesktopEditor(drag);
        var shown = _root.presentDesktopEditor(drag.pane);
        if (phase == 3) {
            desktopShelfResize = false;
        }
        handled = true;
    } else {
        var shelf = editor.pane.codeShelf;
        if (shelf && kind == 2 && button == 1 && phase == 2) {
            var point = _root.desktopCodeLocal(shelf, x, y);
            if (point.x >= shelf._hitWidth - 5 && point.x <= shelf._hitWidth + 3 &&
                point.y >= 0 && point.y < shelf._hitHeight) {
                desktopShelfResize = editor;
                handled = true;
            }
        }
    }
    return handled;
};
