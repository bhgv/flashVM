// Copyright (c) 2026 bhgv
// EN: Draw the read-only compiler label in the source clip.
// RU: Отобразить сообщение компилятора в клипе исходника.


// EN: Lay out note and its one-based line in the borrowed pane. The pane owns
// the label, and its source text and pointer origin stay in place.
// RU: Разместить note и номер строки от единицы в pane. Клип владеет
// подписью. Текст исходника и начало координат указателя остаются на месте.
function paintDesktopErrorStrip(pane, line, note) {
    var width = pane._hitWidth - 8;
    var height = Math.min(90, Math.max(16, pane.body._height - 72));
    var strip = pane.createEmptyMovieClip("compileError", 30);
    strip._x = 4;
    var label = strip.createTextField("message", 1, 6, 2, width - 12, height - 4);
    var format = label.getNewTextFormat();
    format.size = 11;
    format.color = 9314352;
    var formatted = label.setNewTextFormat(format);
    label.multiline = true;
    label.wordWrap = true;
    label.text = note;
    if (line) {
        label.text = "Line " + line + "  " + note;
    }
    height = Math.min(height, label.textHeight + 6);
    label._height = height - 4;
    strip._y = Math.min(pane._hitHeight - height - 4, pane.body._y + pane.body.textHeight + 4);
    pane.body._height = strip._y - pane.body._y - 2;
    var fill = strip.beginFill(16770793, 100);
    var moved = strip.moveTo(0, 0);
    var top = strip.lineTo(width, 0);
    var right = strip.lineTo(width, height);
    var bottom = strip.lineTo(0, height);
    var left = strip.lineTo(0, 0);
    var painted = strip.endFill();
}
