// Copyright (c) 2026 bhgv
// EN: Match unlike path segments by distance along corresponding contours.
// RU: Сопоставлять разные сегменты по расстоянию вдоль подконтуров.


// EN: Sample an open or closed polyline with a common number of intervals.
// RU: Взять точки открытого или замкнутого контура с общим числом интервалов.
desktopSVGContourSamples = function(ring, count) {
    var points = ring[0];
    var closed = ring[1];
    if (closed) {
        points = points.concat([points[0]]);
    }
    var distances = [0];
    var length = 0;
    var area = 0;
    var at = 1;
    while (Math.max(0, points.length - at)) {
        var a = points[at - 1];
        var b = points[at];
        var dx = b[0] - a[0];
        var dy = b[1] - a[1];
        length = length + Math.sqrt(dx * dx + dy * dy);
        area = area + a[0] * b[1] - a[1] * b[0];
        var added = distances.push(length);
        at = at + 1;
    }
    var result = [];
    var segment = 1;
    at = 0;
    while (length * Math.max(0, count + !closed - at)) {
        var target = length * at / count;
        while (Math.max(0, distances.length - segment - 1) * !Math.max(0, distances[segment] - target)) {
            segment = segment + 1;
        }
        var a = points[segment - 1];
        var b = points[segment];
        var span = distances[segment] - distances[segment - 1];
        var t = 0;
        if (span) {
            t = (target - distances[segment - 1]) / span;
        }
        var added = result.push([a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])]);
        at = at + 1;
    }
    return [result, area];
};


// EN: Return sampled intermediate commands for corresponding subpaths.
// RU: Вернуть промежуточные команды для соответствующих подконтуров.
desktopSVGShapeResample = function(left, right, t, geometry) {
    var polygons = geometry[0];
    var samples = geometry[1];
    var first = polygons(left, false);
    var last = polygons(right, false);
    var valid = !(first.length - last.length);
    var nodes = [];
    var part = 0;
    while (valid * Math.max(0, first.length - part) * !Math.max(0, nodes.length - 3967)) {
        var a = first[part];
        var b = last[part];
        var closed = a[1];
        var size = Math.min(128, Math.max(16, Math.max(a[0].length, b[0].length)));
        var start = samples(a, size);
        var end = samples(b, size);
        var p = start[0];
        var q = end[0];
        valid = !(closed - b[1]) * !!p.length * !!q.length;
        if (valid) {
            var offset = 0;
            var direction = 1;
            if (closed) {
                var smallest = 2000000;
                var at = 0;
                while (Math.max(0, q.length - at)) {
                    var dx = p[0][0] - q[at][0];
                    var dy = p[0][1] - q[at][1];
                    var distance = dx * dx + dy * dy;
                    if (Math.max(0, smallest - distance)) {
                        smallest = distance;
                        offset = at;
                    }
                    at = at + 1;
                }
                if (Math.max(0, 0 - start[1] * end[1])) {
                    direction = 0 - 1;
                }
            }
            var at = 0;
            while (Math.max(0, p.length - at)) {
                var pos = offset + direction * at;
                pos = pos - q.length * Math.floor(pos / q.length);
                var x = Math.round(p[at][0] + t * (q[pos][0] - p[at][0]));
                var y = Math.round(p[at][1] + t * (q[pos][1] - p[at][1]));
                var added = nodes.push([!!at * 1, x, y]);
                at = at + 1;
            }
            if (closed) {
                var added = nodes.push([4, 0, 0]);
            }
        }
        part = part + 1;
    }
    var result = false;
    if (valid * !(part - first.length)) {
        result = nodes;
    }
    return result;
};
