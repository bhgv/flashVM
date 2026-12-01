// Copyright (c) 2026 bhgv
// EN: Fit the exact round nib outline of an unclipped straight brush stroke.
// RU: Строить точный круглый контур прямого мазка внутри листа.

asinc function outlineDesktopBrush(points, diameter) {
    var xy = function(at) {
        var point = ("0x" + points.substr(at, 5)) * 1;
        var row = Math.floor(point / 1001);
        return [point - row * 1001, row];
    };
    var coords = function(x, y) {
        return Math.round(x).toString() + " " + Math.round(y).toString() + " ";
    };
    var arc = function(x, y, ax, ay, bx, by) {
        var k = 55228475 / 100000000;
        return "C " + coords(x + ax + k * bx, y + ay + k * by)
            + coords(x + bx + k * ax, y + by + k * ay) + coords(x + bx, y + by);
    };
    var first = xy(0);
    var last = xy(points.length - 5);
    var dx = last[0] - first[0];
    var dy = last[1] - first[1];
    var span = dx * dx + dy * dy;
    var valid = span * Math.max(0, diameter - 1);
    var low = 0;
    var high = span;
    var start = 0;
    var lastOffset = points.length - 5;
    var finish = lastOffset;
    var i = 5;
    while (valid * Math.max(0, lastOffset - i)) {
        var middle = xy(i);
        var ax = middle[0] - first[0];
        var ay = middle[1] - first[1];
        var t = ax * dx + ay * dy;
        valid = !(dx * ay - dy * ax);
        if (Math.max(0, low - t)) {
            low = t;
            start = i;
        }
        if (Math.max(0, t - high)) {
            high = t;
            finish = i;
        }
        i = i + 5;
    }
    var outline = "";
    var a = xy(start);
    var b = xy(finish);
    var margin = Math.ceil(diameter / 2);
    var left = Math.min(a[0], b[0]);
    var right = Math.max(a[0], b[0]);
    var top = Math.min(a[1], b[1]);
    var bottom = Math.max(a[1], b[1]);
    if (valid * !Math.max(0, margin - left) * !Math.max(0, margin - top) *
        !Math.max(0, right + margin - 1000) * !Math.max(0, bottom + margin - 600)) {
        var scale = diameter / (2 * Math.sqrt(span));
        var tx = dx * scale;
        var ty = dy * scale;
        outline = points.substr(start, 5) + points.substr(finish, 5)
            + "M " + coords(a[0] + ty, a[1] - tx) + "L " + coords(b[0] + ty, b[1] - tx)
            + arc(b[0], b[1], ty, 0 - tx, tx, ty)
            + arc(b[0], b[1], tx, ty, 0 - ty, tx)
            + "L " + coords(a[0] - ty, a[1] + tx)
            + arc(a[0], a[1], 0 - ty, tx, 0 - tx, 0 - ty)
            + arc(a[0], a[1], 0 - tx, 0 - ty, ty, 0 - tx) + "Z";
    }
    return outline;
}
