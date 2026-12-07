// Copyright (c) 2026 bhgv
// EN: Present copied draft and selection overlays above the vector paths.
// RU: Показать скопированный черновик и выделение поверх контуров.


// EN: Place the rotation handle for box at the given page units per pixel.
// Shift it sideways when the selected figure's center would cover it.
// RU: Разместить ручку поворота рамки box в единицах листа на пиксель.
// Сдвинуть её вбок, если центр выделенной фигуры перекроет ручку.
desktopSVGRotationHandle = function(box, center, unit) {
    var x = (box[0] + box[2]) / 2;
    var y = box[1] - 12 * unit;
    if (center) {
        var dx = center[0] - x;
        var dy = center[1] - y;
        if (!Math.max(0, dx * dx + dy * dy - 144 * unit * unit)) {
            x = x + 16 * unit * (1 - 2 * !!Math.max(0, dx));
        }
    }
    return [x, y];
};


// EN: Render copied bounds or node handles at the current display scale.
// RU: Нарисовать скопированные границы или узлы в текущем масштабе.
paintDesktopSVGGuides = function(clip, guides, scale, tool) {
    var color = 2581959;
    var weight = 1 / Math.max(scale, 1 / 8);
    var paint = clip.lineStyle(weight, color, 100);
    var box = guides[0];
    if (!(tool - 6)) {
        var w = box[2] - box[0];
        var h = box[3] - box[1];
        paint = clip.moveTo(box[0], box[1]);
        paint = clip.lineTo(box[2], box[1]);
        paint = clip.lineTo(box[2], box[3]);
        paint = clip.lineTo(box[0], box[3]);
        paint = clip.lineTo(box[0], box[1]);
        var at = 0;
        while (Math.max(0, 4 - at)) {
            var dx = at - 2 * Math.floor(at / 2);
            var dy = Math.floor(at / 2);
            paint = _root.paintDesktopSVGRect(clip, box[0] + w * dx - 2 * weight, box[1] + h * dy - 2 * weight,
                4 * weight, 4 * weight, 16777215);
            at = at + 1;
        }
        var knob = _root.desktopSVGRotationHandle(box, guides[5], weight);
        paint = clip.moveTo(box[0] + w / 2, box[1]);
        paint = clip.lineTo(knob[0], knob[1]);
        paint = _root.paintDesktopSVGRect(clip, knob[0] - 2 * weight, knob[1] - 2 * weight,
            4 * weight, 4 * weight, 16777215);
        if (guides[5]) {
            var pivot = _root.paintDesktopSVGPivot(clip, guides[5], scale, guides[6]);
        }
    } else {
        paint = _root.paintDesktopSVGNodes(clip, guides[1], weight, color);
    }
};


// EN: Draw the center handle in the copied page position, highlighting center-edit mode.
// RU: Нарисовать ручку центра в полученной точке листа, выделяя режим настройки.
paintDesktopSVGPivot = function(clip, center, scale, active) {
    var weight = 1 / Math.max(scale, 1 / 8);
    var x = center[0];
    var y = center[1];
    var ink = 2581959;
    var fill = 16777215;
    if (active) {
        ink = 8277784;
        fill = 16763757;
    }
    var line = clip.lineStyle(weight, ink, 100);
    var box = _root.paintDesktopSVGRect(clip, x - 3 * weight, y - 3 * weight, 6 * weight, 6 * weight, fill);
    var line = clip.moveTo(x - 5 * weight, y);
    line = clip.lineTo(x + 5 * weight, y);
    line = clip.moveTo(x, y - 5 * weight);
    line = clip.lineTo(x, y + 5 * weight);
};


// EN: Draw anchors and control guides from the selected path's copied records.
// RU: Нарисовать опоры и направляющие из скопированных записей выделения.
paintDesktopSVGNodes = function(clip, payload, weight, color) {
    var words = payload.split(",");
    var at = 0;
    var px = 0;
    var py = 0;
    while (Math.max(0, words.length - at - 7)) {
        var verb = words[at] * 1;
        var x = words[at + 1] * 1;
        var y = words[at + 2] * 1;
        if (!(verb - 2) + !(verb - 3)) {
            var cx = words[at + 3] * 1;
            var cy = words[at + 4] * 1;
            var linked = clip.moveTo(px, py);
            linked = clip.lineTo(cx, cy);
            linked = _root.paintDesktopSVGRect(clip, cx - 2 * weight, cy - 2 * weight,
                4 * weight, 4 * weight, 16777215);
            if (!(verb - 3)) {
                cx = words[at + 5] * 1;
                cy = words[at + 6] * 1;
                linked = _root.paintDesktopSVGRect(clip, cx - 2 * weight, cy - 2 * weight,
                    4 * weight, 4 * weight, 16777215);
            }
            linked = clip.moveTo(cx, cy);
            linked = clip.lineTo(x, y);
        }
        var fill = 16777215;
        if (words[at + 7] * 1) {
            fill = color;
        }
        var marker = _root.paintDesktopSVGRect(clip, x - 2 * weight, y - 2 * weight,
            4 * weight, 4 * weight, fill);
        px = x;
        py = y;
        at = at + 8;
    }
};
