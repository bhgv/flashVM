// Copyright (c) 2026 bhgv
// EN: Apply a straight brush cut to filled paths without sampling pixels.
// RU: Применять прямой разрез кистью к заливкам без чтения пикселей.


// EN: Split a supported prior shape into the two half-planes of the nib.
// RU: Разделить поддерживаемую фигуру по сторонам кромок кисти.
desktopSVGStrip = function(shape, axis, near, far, clip, clipEdge) {
    var nodes = shape[3];
    var first = 0;
    var a = [];
    var b = [];
    var valid = true;
    var signatures = [];
    while (valid * Math.max(0, nodes.length - first)) {
        var end = first + 1;
        while (Math.max(0, nodes.length - end) * nodes[end][0]) {
            end = end + 1;
        }
        var path = nodes.slice(first, end);
        var words = [];
        var at = 0;
        while (Math.max(0, path.length - at)) {
            var word = words.push(path[at].join(","));
            at = at + 1;
        }
        var key = words.join("|");
        if (!signatures[key]) {
            signatures[key] = true;
            var low = clip(path, axis, near, 1, clipEdge);
            var high = clip(path, axis, far, 0 - 1, clipEdge);
            valid = !!low * !!high;
            if (valid) {
                a = a.concat(low);
                b = b.concat(high);
            }
        }
        first = end;
    }
    var result = false;
    if (valid) {
        result = [];
        if (a.length) {
            var upper = result.push([shape[0], 0, 1, a, "", 0]);
        }
        if (b.length) {
            var lower = result.push([shape[0], 0, 1, b, "", 0]);
        }
    }
    return result;
};


// EN: Adopt one vector outline and supported solid cuts in the same Undo item.
// RU: Принять контур и поддерживаемые разрезы заливок одной записью Undo.
desktopSVGMerge = function(model, kernel) {
    var bounds = kernel[0];
    var strip = kernel[1];
    var clip = kernel[2];
    var edge = kernel[3];
    return function(brush) {
        var nodes = brush[3];
        var list = model.shapes;
        var next = [];
        var at = 0;
        var axis = 0;
        if (!(nodes.length - 8) * !(nodes[1][0] - 1) * !(nodes[4][0] - 1)) {
            axis = !(nodes[0][1] - nodes[1][1]) + 2 * !(nodes[0][2] - nodes[1][2]);
        }
        if (axis) {
            var across = 3 - axis;
            var left = Math.min(nodes[0][across], nodes[1][across]);
            var right = Math.max(nodes[0][across], nodes[1][across]);
            var near = Math.min(nodes[0][axis], nodes[4][axis]);
            var far = Math.max(nodes[0][axis], nodes[4][axis]);
            while (Math.max(0, list.length - at)) {
                var old = list[at];
                var box = bounds(old);
                var cut = false;
                if ((old[0] - brush[0]) * !old[7] * !old[6] * old[2] * !old[1] * !Math.max(0, left - box[across - 1]) *
                    !Math.max(0, box[across + 1] - right) *
                    Math.max(0, far - box[axis - 1]) * Math.max(0, box[axis + 1] - near) * (far - near)) {
                    cut = strip(old, axis, near, far, clip, edge);
                }
                if (cut) {
                    next = next.concat(cut);
                } else {
                    var kept = next.push(old);
                }
                at = at + 1;
            }
        } else {
            next = list.slice();
        }
        var merged = model.mergeFills(next, brush);
        var saved = model.commit(merged);
        if (!saved) {
            next = model.mergeFills(list, brush);
            saved = model.commit(next);
        }
        return saved;
    };
};
