// Copyright (c) 2026 bhgv
// EN: Keep construction data and snap selection gestures in the SVG worker.
// RU: Хранить разметку и привязывать жесты в потоке SVG.


// EN: Install private guide settings and return bounded snapped page points.
// RU: Подключить частные настройки и возвращать привязанные точки в пределах листа.
desktopSVGSnap = function(model) {
    model.rulerOrigin = [0, 0];
    model.rulerSettings = [false, false, [], []];

    // EN: Return the shortest adjustment to an axis guide, within the threshold.
    // RU: Вернуть ближайшее смещение к направляющей в пределах порога.
    var axis = function(guides, value, threshold) {
        var best = threshold + 1;
        var result = 0;
        var at = 0;
        while (Math.max(0, guides.length - at)) {
            var delta = guides[at] - value;
            var distance = Math.abs(delta);
            if (Math.max(0, best - distance) * !Math.max(0, distance - threshold)) {
                best = distance;
                result = delta;
            }
            at = at + 1;
        }
        return [result, best];
    };


    // EN: Evaluate source anchors as a rigid group. Choose the closest guide
    // adjustment on each axis or a whole contour endpoint at a shorter distance.
    // RU: Считать исходные опорные точки жёсткой группой. Выбрать ближайшие
    // направляющие по осям либо целый узел контура на меньшем расстоянии.
    model.snapPoint = function(point, radius, edit) {
        var settings = model.rulerSettings;
        var anchors = [point];
        if (!!edit * !(edit[2] - 1) * !!edit[7].length) {
            var box = model.selectionBounds(edit[7]);
            var x = point[0] - edit[1][0];
            var y = point[1] - edit[1][1];
            anchors = [[box[0] + x, box[1] + y], [box[0] + x, box[3] + y],
                [box[2] + x, box[1] + y], [box[2] + x, box[3] + y],
                [(box[0] + box[2]) / 2 + x, (box[1] + box[3]) / 2 + y]];
        }
        var bestX = radius + 1;
        var bestY = radius + 1;
        var deltaX = 0;
        var deltaY = 0;
        var at = 0;
        while (settings[0] * Math.max(0, anchors.length - at)) {
            var anchor = anchors[at];
            var xHit = axis(settings[2], anchor[0], radius);
            var yHit = axis(settings[3], anchor[1], radius);
            if (Math.max(0, bestX - xHit[1])) {
                bestX = xHit[1];
                deltaX = xHit[0];
            }
            if (Math.max(0, bestY - yHit[1])) {
                bestY = yHit[1];
                deltaY = yHit[0];
            }
            at = at + 1;
        }
        var best = radius * radius + 1;
        if (Math.max(0, radius + 1 - Math.min(bestX, bestY))) {
            best = deltaX * deltaX + deltaY * deltaY;
        }
        var shapes = [];
        var ignored = [];
        if (settings[1]) {
            shapes = model.visiblePaths();
            if (edit) {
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
            if (!shape[7] * !(model.selectionIndex(ignored, shape[5]) + 1)) {
                var nodes = shape[3];
                var segment = 0;
                while (Math.max(0, nodes.length - segment)) {
                    var node = nodes[segment];
                    if (node[0] - 4) {
                        var position = 1 + 2 * !(node[0] - 2) + 4 * !(node[0] - 3);
                        var at = 0;
                        while (Math.max(0, anchors.length - at)) {
                            var dx = node[position] - anchors[at][0];
                            var dy = node[position + 1] - anchors[at][1];
                            var distance = dx * dx + dy * dy;
                            if (Math.max(0, best - distance)) {
                                best = distance;
                                deltaX = dx;
                                deltaY = dy;
                            }
                            at = at + 1;
                        }
                    }
                    segment = segment + 1;
                }
            }
            index = index + 1;
        }
        return [Math.max(0 - 4000, Math.min(5000, Math.round(point[0] + deltaX))),
            Math.max(0 - 2400, Math.min(3000, Math.round(point[1] + deltaY)))];
    };


    // EN: Apply copied settings or resolve a zero using the same snapping as gestures.
    // RU: Применить настройки или вычислить ноль с той же привязкой, что и при жестах.
    model.rulerCommand = function(job) {
        var result = false;
        if (!job[1].indexOf("rulerOrigin")) {
            model.rulerOrigin = model.snapPoint(job[2], job[3], false);
            result = [job[0], "rulerOrigin", model.rulerOrigin];
        } else {
            model.rulerSettings = job[2];
        }
        return result;
    };


    // EN: Snap eligible gesture samples before the existing reducer owns them.
    // RU: Привязать подходящие точки перед передачей штатному обработчику.
    model.snapGesture = function(job) {
        var tool = model.tool;
        var phase = job[2];
        var edit = model.edit;
        var active = model.rulerSettings[0] + model.rulerSettings[1];
        var selecting = !(tool - 6) + !(tool - 7);
        var moving = !!edit * !!(phase - 1) * !!(edit[2] - 3);
        if (active * !!(tool - 8) * (!selecting + moving)) {
            var point = model.snapPoint([job[3], job[4]], Math.max(1, Math.floor(job[5] * 3 / 7)), edit);
            job = job.slice();
            job[3] = point[0];
            job[4] = point[1];
        }
        return job;
    };
};
