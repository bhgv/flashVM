// Copyright (c) 2026 bhgv
// EN: Retain the diagnostic overlay with its visible source pane.
// RU: Удерживать слой диагностики вместе с видимым окном исходника.


// EN: Paint a non-located editor notice without changing the source field's dimensions.
// RU: Показать сообщение без позиции, сохраняя размеры поля исходника.
paintDesktopSourceNotice = function(pane, message) {
    var clip = pane.createEmptyMovieClip("sourceNotice", 31);
    var drawn = _root.paintDesktopDiagnosticBubble(pane, clip, message, [pane.body._x + 14, pane.body._y, 0]);
};


// EN: Reposition the previous range on scroll; with no visible range, retire the overlay.
// RU: Переместить отметку при прокрутке и убрать её, когда диапазон вышел из вида.
paintDesktopDiagnosticOverlay = function(pane, range, mark) {
    var overlay = pane.compileError;
    if (range) {
        var body = pane.body;
        var viewport = [body._x, body._y, body._width, body._height, body.hscroll].join("/");
        var geometry = viewport + "/" + range.join("/") + "/" + body.text;
        if (!overlay || overlay._desktopGeometry != geometry) {
            overlay = pane.createEmptyMovieClip("compileError", 30);
            overlay._desktopGeometry = geometry;
            var point = _root.paintDesktopDiagnosticSpan(body, overlay, range);
            if (point) {
                var drawn = _root.paintDesktopDiagnosticBubble(pane, overlay, mark[4], point);
            }
        }
    } else {
        if (overlay) {
            var removed = overlay.removeMovieClip();
        }
    }
};
