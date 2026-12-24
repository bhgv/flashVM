// Copyright (c) 2026 bhgv
// EN: Draw display cards and their copied field values on the Watch canvas.
// RU: Рисовать карточки и скопированные значения полей на холсте Watch.


// EN: Draw a low-contrast grid behind the independently movable display cards.
// RU: Нарисовать малоконтрастную сетку за подвижными карточками.
paintDesktopWatchGrid = function(viewport) {
    var width = viewport._hitWidth;
    var height = viewport._hitHeight;
    var fill = _root.paintDesktopSVGRect(viewport, 0, 0, width, height, 15658734);
    var ink = viewport.lineStyle(1, 14737632, 100);
    var at = 25;
    while (at < width) {
        var moved = viewport.moveTo(at, 0);
        var drawn = viewport.lineTo(at, height);
        at = at + 25;
    }
    var at = 25;
    while (at < height) {
        var moved = viewport.moveTo(0, at);
        var drawn = viewport.lineTo(width, at);
        at = at + 25;
    }
};


// EN: Paint one draggable title followed by the copied value and its visible fields.
// RU: Нарисовать перетаскиваемый заголовок, значение и открытые поля.
paintDesktopWatchDisplay = function(watch, cards, display, index) {
    var pin = display[0];
    var card = cards.createEmptyMovieClip("display" + index, index + 1);
    pin.displayName = "display" + index;
    card.display = display;
    card._x = pin.position[0];
    card._y = pin.position[1];
    card._hitWidth = display[2];
    card._hitHeight = display[3];
    var border = 8028816;
    if (watch.selectedDisplay == pin) {
        border = 4426420;
    }
    var outline = _root.paintDesktopSVGRect(card, 0, 0, display[2], display[3], border);
    var fill = _root.paintDesktopSVGRect(card, 1, 1, display[2] - 2, display[3] - 2, 16777215);
    var header = _root.paintDesktopSVGRect(card, 1, 1, display[2] - 2, 21, 13227491);
    var title = _root.desktopCodeText(card, "expression", 1, 5, 2, display[2] - 27, 19, 1303657);
    title.text = pin[1];
    var fold = _root.desktopCodeText(card, "fold", 2, display[2] - 20, 2, 18, 19, 1303657);
    if (display[1][0][3]) {
        fold.text = "−";
        if (pin.folded) {
            fold.text = "+";
        }
    }
    var fields = card.createEmptyMovieClip("fields", 3);
    fields._x = 2;
    fields._y = desktopWatchDisplayTitle;
    var rows = display[1];
    var at = 0;
    while (at < rows.length) {
        var painted = _root.paintDesktopWatchDisplayField(watch, fields, pin, rows[at], at, display[2] - 4);
        at = at + 1;
    }
    if (display[4] > desktopWatchDisplayPage) {
        var pager = card.createEmptyMovieClip("pager", 4);
        var y = desktopWatchDisplayTitle + rows.length * desktopWatchDisplayLine;
        var left = _root.paintDesktopSVGSceneButton(pager, 1, "‹", [2, y, 22, 17], false);
        var right = _root.paintDesktopSVGSceneButton(pager, 2, "›", [display[2] - 25, y, 22, 17], false);
        var label = _root.desktopCodeText(pager, "range", 3, 26, y, display[2] - 52, 16, 2107702);
        var first = pin.fieldPage * desktopWatchDisplayPage + 1;
        label.text = first + "–" + (first + rows.length - 2) + " / " + display[4];
    }
};


// EN: Highlight individual changed fields and preserve per-path number and string formats.
// RU: Выделять изменившиеся поля и сохранять форматы чисел и строк по пути.
paintDesktopWatchDisplayField = function(watch, fields, pin, row, index, width) {
    var field = row[0];
    var line = fields.createEmptyMovieClip("field" + index, index + 1);
    line._hitWidth = width;
    line._hitHeight = desktopWatchDisplayLine;
    line._y = index * desktopWatchDisplayLine;
    var background = 16777215;
    var color = 2057612;
    var changed = row.removed || (field[2] != "Unavailable" && watch.changed[row[1]]);
    if (changed) {
        background = 16771026;
        color = 9832756;
    } else {
        if (watch.selected == row[1] && watch.selectedDisplay == pin) {
            background = 15134974;
        }
    }
    var filled = _root.paintDesktopSVGRect(line, 0, 0, width, desktopWatchDisplayLine, background);
    var indent = Math.min(row[2], 5) * 8;
    var divider = Math.floor(width * 44 / 100);
    var at = 5;
    if (index) {
        var prefix = "";
        if (row[3]) {
            prefix = "+ ";
            if (row[4]) {
                prefix = "− ";
            }
        }
        var name = _root.desktopCodeText(line, "name", 1, indent + 4, 0, divider - indent, 17, 2110501);
        name.text = prefix + field[3];
        at = divider + 6;
    }
    var value = _root.desktopCodeText(line, "value", 2, at, 0, width - at - 5, 17, color);
    value.text = _root.desktopWatchRowValue(watch, row);
};
