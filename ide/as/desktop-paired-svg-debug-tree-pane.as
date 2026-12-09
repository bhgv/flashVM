// Copyright (c) 2026 bhgv
// EN: Render the live clip sidebar, highlight and tree navigation on the floating movie pane.
// RU: Рисовать дерево клипов, выделение и навигацию в плавающем окне ролика.


// EN: Reserve a sidebar alongside the guest image in a debug pane.
// RU: Зарезервировать место для дерева рядом с кадром отлаживаемого ролика.
desktopMovieClipShelfWidth = function(pane) {
    return Math.min(196, Math.floor(pane._hitWidth * 0.37));
};


// EN: Return the display indent, hiding rows outside the scope or below a folded parent.
// RU: Вычислить отступ, скрывая строки за пределами выбранного клипа или под свёрнутым родителем.
desktopMovieClipIndent = function(tree, row) {
    var indent = 0;
    var node = row;
    while (node && node[0] != tree.focus && indent >= 0) {
        var parent = node[1];
        if (parent == 0) {
            node = false;
            if (tree.focus) {
                indent = 0 - 1;
            }
        } else {
            if (tree.closed["clip:" + parent] && parent != tree.focus) {
                indent = 0 - 1;
            } else {
                node = tree.byId["clip:" + parent];
                indent = indent + 1;
            }
        }
    }
    return indent;
};


// EN: Display the symbol and live instance separately. A SWF dictionary ID
// identifies the definition, whereas a debug ID identifies this placement.
// RU: Показать ресурс и его живой экземпляр отдельно. ID ресурса относится
// к словарю SWF, а номер отладчика — к одному размещению.
desktopMovieClipCaption = function(row) {
    var instance = row[8];
    var title = "Stage";
    var detail = "Stage";
    if (row[1] == 0) {
        if (instance) {
            title = instance;
        }
    } else {
        var symbol = row.projectSymbol;
        title = row[12];
        detail = row[7];
        if (symbol) {
            title = symbol[1];
            if (symbol[0] == "Graphics") {
                detail = "Graphics";
                if (!title) {
                    title = "Graphics";
                }
            }
        }
        if (!title && row[9].indexOf("MovieClip-") == 0) {
            var source = row[9].split("/");
            title = source[0];
        }
        if (!title) {
            title = "MovieClip";
            if (instance) {
                title = instance;
            } else {
                if (row[10] > 0) {
                    title = "SWF #" + row[10];
                }
            }
        }
        if (instance && instance != title) {
            detail = detail + " · " + instance;
        }
        title = "#" + row[0] + " " + title;
    }
    return [title, detail];
};


// EN: Draw one visible row with its identity, role and local frame counter.
// RU: Нарисовать видимую строку с идентификатором, ролью и локальным кадром.
paintDesktopMovieClipRow = function(list, tree, entry, width, at) {
    var row = entry[0];
    var indent = Math.min(7, entry[1]) * 9;
    var y = 32 * at;
    var fill = list.createEmptyMovieClip("row" + at, at * 4 + 1);
    var selected = row[0] == tree.selected;
    if (selected) {
        var drawn = _root.paintDesktopSVGRect(fill, 0, y, width, 31, 15203167);
    }
    var disclosure = "";
    if (tree.children["clip:" + row[0]] && row[0] != tree.focus) {
        disclosure = "▾";
        if (tree.closed["clip:" + row[0]]) {
            disclosure = "▸";
        }
    }
    var marker = _root.desktopCodeText(list, "marker" + at, at * 4 + 2, indent, y, 14, 18, 2107702);
    marker.text = disclosure;
    var label = _root.desktopCodeText(list, "clip" + at, at * 4 + 3, indent + 12, y,
        width - indent - 12, 18, 2107702);
    var caption = _root.desktopMovieClipCaption(row);
    label.text = caption[0];
    var info = _root.desktopCodeText(list, "clipInfo" + at, at * 4 + 4, indent + 12, y + 14,
        width - indent - 12, 17, 4608359);
    info.text = caption[1] + " · " + row[2] + "/" + row[3];
    if (row[1] != 0) {
        info.text = info.text + " · z " + row[4];
    }
};


// EN: Fit the tree and its navigation into this pane, keeping it outside the guest bitmap.
// RU: Вписать дерево с навигацией за пределами растрового кадра гостя.
paintDesktopMovieClipTree = function(editor, pane) {
    var tree = _root.desktopMovieClipTree(editor);
    var previous = pane.getInstanceAtDepth(32);
    if (previous) {
        var removed = previous.removeMovieClip();
    }
    var shelf = pane.createEmptyMovieClip("debugClips", 32);
    shelf._x = 6;
    shelf._y = 51;
    var width = _root.desktopMovieClipShelfWidth(pane) - 8;
    var height = Math.max(0, pane._hitHeight - 80);
    var bg = _root.paintDesktopSVGRect(shelf, 0, 0, width, height, 15726320);
    var back = _root.paintDesktopSVGSceneButton(shelf, 1, "‹", [0, 0, 21, 19], _root.desktopMovieClipVisit(tree, 0 - 1) >= 0);
    var forward = _root.paintDesktopSVGSceneButton(shelf, 2, "›", [21, 0, 21, 19], _root.desktopMovieClipVisit(tree, 1) >= 0);
    var stage = _root.paintDesktopSVGSceneButton(shelf, 3, "Stage", [43, 0, 46, 19], tree.focus == 0);
    var label = "Frames";
    if (tree.timeline) {
        label = "Clips";
    }
    if (tree.truncated && !tree.timeline) {
        label = "Frames…";
    }
    var mode = _root.paintDesktopSVGSceneButton(shelf, 4, label, [89, 0, width - 89, 19], false);
    if (tree.timeline) {
        var painted = _root.paintDesktopMovieClipFrames(tree, shelf, width, height);
    } else {
        var painted = _root.paintDesktopMovieClipRows(tree, shelf, width, height);
    }
    shelf.treeRevision = tree.revision;
    shelf.hitWidth = width;
    shelf.hitHeight = height;
};


// EN: Paint the current slice of the hierarchy and retain its hit rows.
// RU: Нарисовать видимый участок иерархии и сохранить строки для нажатий.
paintDesktopMovieClipRows = function(tree, shelf, width, height) {
    var rows = [];
    var at = 0;
    while (at < tree.rows.length) {
        var row = tree.rows[at];
        var indent = _root.desktopMovieClipIndent(tree, row);
        if (indent >= 0) {
            var added = rows.push([row, indent]);
        }
        at = at + 1;
    }
    var count = Math.max(0, Math.floor((height - 23) / 32));
    tree.scrollMax = Math.max(0, rows.length - count);
    tree.scroll = Math.min(tree.scrollMax, tree.scroll);
    tree.visible = rows.slice(tree.scroll, tree.scroll + count);
    var list = shelf.createEmptyMovieClip("list", 5);
    list._y = 21;
    at = 0;
    while (at < tree.visible.length) {
        var painted = _root.paintDesktopMovieClipRow(list, tree, tree.visible[at], width, at);
        at = at + 1;
    }
};


// EN: Paint the selected instance's bounds in the same pixels as the guest bitmap.
// RU: Нарисовать рамку выделенного экземпляра в координатах растра гостя.
paintDesktopMovieClipBox = function(editor, film) {
    var outline = film.getInstanceAtDepth(2);
    if (!outline) {
        outline = film.createEmptyMovieClip("selectedMovieClip", 2);
    }
    var cleared = outline.clear();
    var box = editor.movieClipTree.box;
    if (box && box[2] > 0 && box[3] > 0) {
        var x = box[0];
        var y = box[1];
        var right = x + box[2];
        var bottom = y + box[3];
        var style = outline.lineStyle(2, 698368, 100);
        var start = outline.moveTo(x, y);
        var edge = outline.lineTo(right, y);
        var edge = outline.lineTo(right, bottom);
        var edge = outline.lineTo(x, bottom);
        var edge = outline.lineTo(x, y);
    }
};
