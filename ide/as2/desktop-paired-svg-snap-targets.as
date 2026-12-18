// Copyright (c) 2026 bhgv
// EN: Offer the bounding box, visible contours and rotation centers as snap targets.
// RU: Проверять габаритную рамку, видимые контуры и центры вращения при привязке.


// EN: Bind point comparison helpers to the worker's current document and cached bounds.
// RU: Привязать сравнение точек к документу потока и кэшу габаритов.
desktopSVGSnapTargets = function(model, bounds, helpers) {
    var boxPoints = helpers[0];
    var match = helpers[1];
    var ends = helpers[2];


    // EN: Compare eligible targets with the moving anchors and update the best match.
    // RU: Сравнить допустимые цели с движущимися опорами и обновить лучшее совпадение.
    return function(anchors, edit, centerDrag, nearest) {
        var settings = model.rulerSettings;
        if (centerDrag) {
            var points = boxPoints(bounds(edit[0]));
            var at = 0;
            while (Math.max(0, points.length - at)) {
                match(points[at], anchors, nearest);
                at = at + 1;
            }
        }
        var shapes = [];
        var ignored = [];
        if (settings[1]) {
            shapes = model.visiblePaths();
            if (!!edit * !centerDrag) {
                var picked = model.picked();
                var at = 0;
                while (Math.max(0, picked.length - at)) {
                    var saved = ignored.push(model.shapes[picked[at]][5]);
                    at = at + 1;
                }
            }
        }
        var index = 0;
        while (Math.max(0, shapes.length - index)) {
            var shape = shapes[index];
            if (!(model.selectionIndex(ignored, shape[5]) + 1)) {
                if (!centerDrag + !!(edit[0][5] - shape[5])) {
                    match(model.rotationCenter(shape, bounds(shape)), anchors, nearest);
                }
                if (!shape[7]) {
                    ends(shape[3], false, anchors, nearest);
                } else {
                    if (centerDrag) {
                        var leaves = model.paintParts(shape, model.scene[1], false);
                        var at = 0;
                        while (Math.max(0, leaves.length - at)) {
                            var leaf = leaves[at];
                            if (!leaf[2]) {
                                ends(leaf[0][3], leaf[1], anchors, nearest);
                            }
                            at = at + 1;
                        }
                    }
                }
            }
            index = index + 1;
        }
    };
};
