// Copyright (c) 2026 bhgv
// EN: Clip closed vector subpaths at the straight sides of a brush stroke.
// RU: Обрезать замкнутые векторные контуры по прямым краям мазка.


// EN: Return one retained line/curve fragment or indicate a cut through a curve.
// RU: Вернуть оставшуюся часть отрезка или кривой либо указать пересечение кривой.
desktopSVGClipEdge = function(a, b, axis, edge, sign) {
    var from = !Math.max(0, sign * (a[axis] - edge));
    var until = !Math.max(0, sign * (b[axis] - edge));
    var bend = !(b[0] - 2) + !(b[0] - 3);
    var crossing = !!(from - until);
    var refused = false;
    var contact = false;
    if (bend) {
        var control = !Math.max(0, sign * (b[axis + 2] - edge));
        var last = control;
        if (!(b[0] - 3)) {
            last = !Math.max(0, sign * (b[axis + 4] - edge));
        }
        refused = !!(crossing + Math.abs(from - control) + Math.abs(from - last));
    } else {
        if (crossing) {
            var other = 3 - axis;
            var t = (edge - a[axis]) / (b[axis] - a[axis]);
            var coordinate = Math.round(a[other] + (b[other] - a[other]) * t);
            contact = [1, coordinate, coordinate];
            contact[axis] = edge;
        }
    }
    return [refused, contact, until];
};


// EN: Clip one closed subpath, copying cubic and quadratic commands that stay inside.
// RU: Обрезать замкнутый подконтур, копируя оставшиеся кубические и квадратичные команды.
desktopSVGClipContour = function(nodes, axis, edge, sign, clipEdge) {
    var first = nodes[0];
    var last = first;
    var output = [];
    var valid = !(nodes[nodes.length - 1][0] - 4);
    var at = 1;
    if (!Math.max(0, sign * (first[axis] - edge))) {
        var kept = output.push(first);
    }
    while (valid * Math.max(0, nodes.length - at)) {
        var node = nodes[at];
        var closing = !(node[0] - 4);
        if (closing) {
            node = [1, first[1], first[2]];
        }
        var part = clipEdge(last, node, axis, edge, sign);
        valid = !part[0];
        var entry = part[1];
        if (entry) {
            if (!output.length) {
                entry[0] = 0;
            }
            var intersection = output.push(entry);
        }
        if (part[2] * !closing) {
            var retained = output.push(node);
        }
        last = node;
        at = at + 1;
    }
    var result = false;
    if (valid) {
        result = [];
        if (Math.max(0, output.length - 2)) {
            var end = output.push([4, 0, 0]);
            result = output;
        }
    }
    return result;
};
