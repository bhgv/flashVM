// Copyright (c) 2026 bhgv
// EN: Layout a scrollable completion list beside the source caret.
// RU: Разместить прокручиваемые подсказки рядом с курсором исходника.


// EN: Draw one selectable row. The second column lists kind and origin.
// RU: Нарисовать выбираемую строку. Во второй колонке находятся вид и источник.
paintDesktopCodeChoice = function(pane, row, depth, y, width, selected) {
    var item = pane.createEmptyMovieClip("choice" + depth, depth);
    item._y = y;
    item._hitWidth = width;
    item._hitHeight = 19;
    var fill = _root.paintDesktopSVGRect(item, 0, 0, width, 19, 16250873 - selected * 1051693);
    var split = Math.max(65, Math.floor(width * 39 / 100));
    var name = _root.desktopCodeText(item, "name", 1, 5, 1, split - 6, 18, _root.desktopCodeKindColor(row[1]));
    name.text = row[0];
    var detail = _root.desktopCodeText(item, "detail", 2, split, 1, width - split - 3, 18, 4738905);
    var owner = row[2];
    if (owner) {
        owner = owner + " · ";
    }
    detail.text = row[1] + " · " + owner + row[3];
};


// EN: Rebuild only the visible page and its native scrollbar geometry.
// RU: Обновить лишь видимую страницу и геометрию её полосы прокрутки.
paintDesktopCodeCompletion = function(editor) {
    var pane = editor.pane;
    var old = pane.getInstanceAtDepth(22);
    if (old) {
        var removed = old.removeMovieClip();
    }
    var popup = editor.codePopup;
    if (!!popup * !!popup.rows.length * !!pane.body) {
        var body = pane.body;
        var width = Math.max(85, Math.min(396, pane._hitWidth - 12));
        var available = Math.max(1, Math.floor((pane._hitHeight - body._y - 12) / 19));
        var count = Math.min(8, Math.min(available, popup.rows.length));
        var height = 19 * count + 2;
        var local = editor.frame[2].substr(0, Math.max(0, popup.prefix[3] - editor.frame[5][0]));
        var lines = local.split("\n");
        var y = body._y + lines.length * 15;
        if (Math.max(0, y + height - pane._hitHeight + 4)) {
            y = Math.max(body._y, y - height - 19);
        }
        var x = body._x + Math.max(0, editor.frame[5][3] * 6 - body.hscroll);
        var popupClip = pane.createEmptyMovieClip("codeComplete", 22);
        popupClip._x = Math.max(4, Math.min(x, pane._hitWidth - width - 4));
        popupClip._y = y;
        popupClip._hitWidth = width;
        popupClip._hitHeight = height;
        var border = _root.paintDesktopSVGRect(popupClip, 0, 0, width, height, 3103585);
        popup.page = count;
        var range = Math.max(0, popup.rows.length - count);
        popup.top = Math.max(0, Math.min(range, popup.top));
        var barWidth = 10 * !!range;
        var i = 0;
        while (Math.max(0, count - i)) {
            var row = popup.top + i;
            var painted = _root.paintDesktopCodeChoice(popupClip, popup.rows[row], i + 1, 1 + 19 * i,
                width - barWidth - 2, !(row - popup.selected));
            i = i + 1;
        }
        popup.bar = false;
        if (range) {
            var bar = popupClip.createEmptyMovieClip("bar", 10);
            popup.bar = _root.desktopScrollbarGeometry(height - 2, popup.rows.length, count, popup.top / range);
            var scrollbar = _root.paintDesktopScrollbar(bar, width - 11, 1, height - 2, true, popup.bar);
        }
    }
};
