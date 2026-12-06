// Copyright (c) 2026 bhgv
// EN: Keep horizontal and vertical camera scrollbars in the SVG pane.
// RU: Показывать горизонтальную и вертикальную полосы камеры в окне SVG.


// EN: Draw the bars in the reserved strips. Their ranges describe document units.
// RU: Нарисовать полосы на отведённом месте. Диапазоны заданы в единицах документа.
paintDesktopSVGScroll = function(editor) {
    var clip = editor.pane.drawingScroll;
    if (!clip) {
        clip = editor.pane.createEmptyMovieClip("drawingScroll", 11);
        clip.key = "";
    }
    clip._visible = !editor.sceneTesting;
    var camera = editor.frame[4];
    var width = editor.drawWidth;
    var height = editor.drawHeight;
    clip._x = editor.paper._x;
    clip._y = editor.paper._y;
    var key = width + "|" + height + "|" + camera.join("|");
    if (Math.abs(key.length - clip.key.length) + !!key.indexOf(clip.key)) {
        clip.key = key;
        var cleared = clip.clear();
        var scale = editor.scale * camera[0] / 100;
        var column = Math.min(9000, width / scale);
        var row = Math.min(5400, height / scale);
        editor.scrollX = _root.desktopScrollbarGeometry(width, 9000, column,
            (camera[1] + 4000 - column / 2) / Math.max(1, 9000 - column));
        editor.scrollY = _root.desktopScrollbarGeometry(height, 5400, row,
            (camera[2] + 2400 - row / 2) / Math.max(1, 5400 - row));
        var across = _root.paintDesktopScrollbar(clip, 0, height, width, false, editor.scrollX);
        var down = _root.paintDesktopScrollbar(clip, width, 0, height, true, editor.scrollY);
        var corner = _root.paintDesktopSVGRect(clip, width, height, 10, 10, 14214375);
    }
};


// EN: Coalesce successive unobserved positions without crossing another worker command.
// RU: Объединить ещё не принятые позиции, сохраняя порядок относительно других команд.
queueDesktopSVGScroll = function(editor, vertical, fraction) {
    var visible = (editor.drawWidth * !vertical + editor.drawHeight * vertical) * 100 /
        (editor.scale * editor.frame[4][0]);
    var job = ["camera", vertical, fraction, visible];
    var last = editor.queue[editor.queue.length - 1];
    var merged = false;
    if (last) {
        if (!last[0][0].indexOf("camera") * !(last[0][1] - vertical)) {
            last[0] = job;
            merged = true;
        }
    }
    if (!merged) {
        var queued = _root.queueDesktopEditorJob(editor, job, false);
    }
};


// EN: Map a stage point into borrowed scrollbar coordinates.
// RU: Преобразовать точку сцены в координаты заимствованных полос.
desktopSVGScrollPoint = function(editor, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    var placed = editor.pane.drawingScroll.globalToLocal(point);
    return point;
};


// EN: Claim only the bars; subsequent drag samples stay with this pane until release.
// RU: Захватить только полосы; следующие точки жеста остаются в окне до отпускания.
routeDesktopSVGScroll = function(kind, code, phase, x, y) {
    var capture = desktopSVGScrollCapture;
    var handled = false;
    if (capture) {
        var captured = capture[0];
        if (captured.closed + !captured.pane.drawingScroll._visible + !(kind - 8) * !(code - 6)) {
            desktopSVGScrollCapture = false;
        } else {
            if (!(kind - capture[1]) * !(code - capture[2])) {
                var point = _root.desktopSVGScrollPoint(captured, x, y);
                var vertical = capture[3];
                var geometry = captured.scrollX;
                if (vertical) {
                    geometry = captured.scrollY;
                }
                var fraction = _root.desktopScrollbarFraction(point.x * !vertical + point.y * vertical,
                    capture[4], geometry);
                var moved = _root.queueDesktopSVGScroll(captured, vertical, fraction);
                if (!(phase - 3)) {
                    desktopSVGScrollCapture = false;
                }
                handled = true;
            }
        }
    }
    var editor = desktopPointerPane._desktopVector;
    var mouse = !(kind - 2) * !(code - 1) * !(phase - 2);
    var touch = !(kind - 8) * !(code - 1) * !(phase - 1);
    if (!handled * (mouse + touch) * !!editor.pane.drawingScroll._visible * !editor.closed) {
        var point = _root.desktopSVGScrollPoint(editor, x, y);
        var width = editor.drawWidth;
        var height = editor.drawHeight;
        var across = !(Math.max(0, 0 - point.x) + Math.max(0, point.x - width) +
            Math.max(0, height - point.y) + Math.max(0, point.y - height - 10));
        var down = !(Math.max(0, 0 - point.y) + Math.max(0, point.y - height) +
            Math.max(0, width - point.x) + Math.max(0, point.x - width - 10));
        if (across + down) {
            var position = point.x;
            var geometry = editor.scrollX;
            if (down) {
                position = point.y;
                geometry = editor.scrollY;
            }
            if (geometry[1]) {
                var grab = _root.desktopScrollbarGrab(position, geometry);
                desktopSVGScrollCapture = [editor, kind, code, down, grab];
                var fraction = _root.desktopScrollbarFraction(position, grab, geometry);
                var moved = _root.queueDesktopSVGScroll(editor, down, fraction);
            }
            handled = true;
        }
    }
    if (handled) {
        handled = hostInput.accept();
    }
    return handled;
};
