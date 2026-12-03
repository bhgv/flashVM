// Copyright (c) 2026 bhgv
// EN: Select SVG objects and nodes inside a drag rectangle.
// RU: Выбирать фигуры и узлы в прямоугольнике перетаскивания.


// EN: Bind the press-time selection to a marquee reducer for the copied endpoints.
// RU: Подключить выбор рамкой по переданным точкам и исходному выделению.
desktopSVGMarquee = function(model, bounds) {
    // EN: Select enclosing objects or anchors relative to the press-time set.
    // RU: Выделить фигуры или узлы внутри рамки относительно начального списка.
    var marquee = function(first, last) {
        var saved = model.marquee;
        var left = Math.min(first[0], last[0]);
        var right = Math.max(first[0], last[0]);
        var top = Math.min(first[1], last[1]);
        var bottom = Math.max(first[1], last[1]);
        var indices = saved[0].slice();
        var list = model.shapes;
        var at = 0;
        if (saved[1]) {
            list = list[model.selected][3];
            while (Math.max(0, list.length - at)) {
                var node = list[at];
                var outside = Math.max(0, left - node[1]) + Math.max(0, node[1] - right) +
                    Math.max(0, top - node[2]) + Math.max(0, node[2] - bottom);
                if (!!(node[0] - 4) * !outside *
                    !(model.selectionIndex(indices, at) + 1)) {
                    var added = indices.push(at);
                }
                at = at + 1;
            }
            model.anchors = indices;
            model.node = 0 - 1;
            if (indices.length) {
                model.node = indices[indices.length - 1];
            }
            model.controlPoint = 1;
        } else {
            while (Math.max(0, list.length - at)) {
                var box = bounds(list[at]);
                var outside = Math.max(0, left - box[0]) + Math.max(0, box[2] - right) +
                    Math.max(0, top - box[1]) + Math.max(0, box[3] - bottom);
                if (!outside *
                    !(model.selectionIndex(indices, at) + 1)) {
                    var added = indices.push(at);
                }
                at = at + 1;
            }
            model.select(indices);
        }
    };


    return marquee;
};
