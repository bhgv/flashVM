// Copyright (c) 2026 bhgv
// EN: Highlight the visible fragments of a diagnosed source range.
// RU: Подсвечивать видимые части диапазона ошибки в исходнике.


// EN: Shape each visible row of the compiler span and return the first visible anchor.
// RU: Отметить видимые строки диапазона и вернуть первую видимую позицию стрелки.
paintDesktopDiagnosticSpan = function(body, clip, range) {
    var rows = body.text.split("\n");
    var leading = body.getNewTextFormat().leading || 0;
    var height = Math.max(1, (body.textHeight + leading) / rows.length);
    var at = 0;
    var base = 0;
    var first = false;
    while (at < rows.length && base <= range[1]) {
        var end = base + rows[at].scalarCount();
        var y = body._y + 2 + at * height;
        if (range[0] <= end && (range[1] > base || range[0] == base) && y < body._y + body._height - 2) {
            var point = _root.paintDesktopDiagnosticRow(body, clip, y, height,
                Math.max(base, range[0]), Math.min(end, range[1]));
            if (!first && point) {
                first = point;
            }
        }
        base = end + 1;
        at = at + 1;
    }
    return first;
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
