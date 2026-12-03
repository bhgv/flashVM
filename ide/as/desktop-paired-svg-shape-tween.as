// Copyright (c) 2026 bhgv
// EN: Sample corresponding anchors and handles of two editable key paths.
// RU: Интерполировать соответствующие опоры и ручки двух ключевых контуров.


// EN: Sample matching controls directly; use contour distance if spans differ.
// RU: Интерполировать совпадающие ручки, а разные сегменты сопоставить по длине.
desktopSVGShapeTween = function(left, right, t, fallback) {
    var before = left[3];
    var after = right[3];
    var valid = !(before.length - after.length) * !left[7] * !right[7];
    var nodes = [];
    var at = 0;
    while (valid * Math.max(0, before.length - at)) {
        var a = before[at];
        var b = after[at];
        valid = !(a[0] - b[0]);
        var node = [a[0], 0, 0];
        var pairs = 1 + !(a[0] - 2) + 2 * !(a[0] - 3) - !(a[0] - 4);
        var p = 1;
        while (valid * Math.max(0, pairs * 2 - p + 1)) {
            node[p] = Math.round(a[p] + t * (b[p] - a[p]));
            p = p + 1;
        }
        var added = nodes.push(node);
        at = at + 1;
    }
    if (!valid * !left[7] * !right[7]) {
        var resample = fallback[0];
        nodes = resample(before, after, t, [fallback[1], fallback[2]]);
    }
    var result = left;
    if (nodes) {
        result = left.slice();
        result[3] = nodes;
        result[5] = 0;
        if (!valid) {
            result[4] = "";
        }
    }
    return result;
};
