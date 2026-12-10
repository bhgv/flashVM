// Copyright (c) 2026 bhgv
// EN: Highlight the visible fragments of a diagnosed source range.
// RU: Подсвечивать видимые части диапазона ошибки в исходнике.


// EN: Return the displayed lines and row height of the unwrapped TextField body.
// RU: Вернуть отображаемые строки и высоту строки поля body без переноса.
desktopDiagnosticRows = function(body) {
    var rows = body.text.split("\n");
    var leading = body.getNewTextFormat().leading || 0;
    return [rows, Math.max(1, (body.textHeight + leading) / rows.length)];
};


// EN: Return the visible vertical band of the focused editor's insertion caret.
// RU: Вернуть видимую вертикальную полосу строки с кареткой редактора в фокусе.
desktopDiagnosticCaret = function(editor, body) {
    var band = false;
    if (body && editor.focused && editor.frame && editor.frame[5][2] >= 0) {
        var lines = _root.desktopDiagnosticRows(body);
        var row = 0;
        var end = lines[0][row].scalarCount();
        var caret = editor.frame[5][2];
        while (row + 1 < lines[0].length && caret > end) {
            row = row + 1;
            end = end + 1 + lines[0][row].scalarCount();
        }
        var top = body._y + 2 + row * lines[1];
        var bottom = Math.min(top + lines[1], body._y + body._height - 2);
        if (bottom > top) {
            band = [top, bottom];
        }
    }
    return band;
};


// EN: Paint the range on clip and return its first and last visible row anchors.
// RU: Отметить диапазон на clip и вернуть точки первой и последней видимых строк.
paintDesktopDiagnosticSpan = function(body, clip, range) {
    var lines = _root.desktopDiagnosticRows(body);
    var rows = lines[0];
    var height = lines[1];
    var at = 0;
    var base = 0;
    var first = false;
    var last = false;
    while (at < rows.length && base <= range[1]) {
        var end = base + rows[at].scalarCount();
        var y = body._y + 2 + at * height;
        if (range[0] <= end && (range[1] > base || range[0] == base) && y < body._y + body._height - 2) {
            var point = _root.paintDesktopDiagnosticRow(body, clip, y, height,
                Math.max(base, range[0]), Math.min(end, range[1]));
            if (point) {
                if (!first) {
                    first = point;
                }
                last = point;
            }
        }
        base = end + 1;
        at = at + 1;
    }
    var anchors = false;
    if (first) {
        anchors = [first, last];
    }
    return anchors;
};


// EN: Draw one half-open segment using native shaped caret positions and horizontal clipping.
// RU: Отметить полуинтервал по нативным позициям каретки с горизонтальным отсечением.
paintDesktopDiagnosticRow = function(body, clip, y, height, first, last) {
    var edge = body._x + 2;
    var a = edge + body.getCaretX(first) - body.hscroll;
    var b = edge + body.getCaretX(last) - body.hscroll;
    var left = Math.max(edge, Math.min(a, b));
    var right = Math.min(body._x + body._width - 2, Math.max(a, b) + 2);
    var point = false;
    if (right > left) {
        var fill = clip.beginFill(16563091, 28);
        var start = clip.moveTo(left, y);
        var top = clip.lineTo(right, y);
        var edgeY = Math.min(y + height, body._y + body._height - 2);
        var bottom = clip.lineTo(right, edgeY);
        var leftSide = clip.lineTo(left, edgeY);
        var closed = clip.lineTo(left, y);
        var filled = clip.endFill();
        var underline = _root.paintDesktopSVGRect(clip, left, edgeY - 2, right - left, 2, 12531998);
        point = [Math.min(right, Math.max(left, a + 2)), y, edgeY - y];
        clip._desktopDiagnosticRange = [first, last];
    }
    return point;
};
