// Copyright (c) 2026 bhgv
// EN: Present copied draft and selection overlays above the vector paths.
// RU: Показать скопированный черновик и выделение поверх контуров.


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
        paint = clip.moveTo(box[0] + w / 2, box[1]);
        paint = clip.lineTo(box[0] + w / 2, box[1] - 12 * weight);
        paint = _root.paintDesktopSVGRect(clip, box[0] + w / 2 - 2 * weight, box[1] - 14 * weight,
            4 * weight, 4 * weight, 16777215);
    } else {
        paint = _root.paintDesktopSVGNodes(clip, guides[1], weight, color);
    }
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
