// Copyright (c) 2026 bhgv
// EN: Admit a fitted outline or construct circular-nib geometry directly.
// RU: Принять готовый контур или построить геометрию круглой кисти напрямую.


// EN: Bind geometry builders and commit one copied brush or Pen trajectory.
// RU: Подключить построение геометрии и принять одну копию мазка кисти или пера.
desktopSVGBrush = function(decode, insert, capsule, fit, merge) {
    var point = function(samples, at) {
        var packed = ("0x" + samples.substr(at, 5)) * 1;
        var y = Math.floor(packed / 1001);
        return [packed - 1001 * y, y];
    };
    var fitted = function(samples, stride, width, tool, outline) {
        var nodes = [];
        if (outline) {
            nodes = decode(outline);
        }
        if (!nodes.length) {
            var last = samples.length - stride;
            var at = 0;
            var first = point(samples, 0);
            var prior = first;
            if (!(tool - 5)) {
                var move = nodes.push([0, first[0], first[1]]);
            }
            var step = Math.max(1, Math.ceil(samples.length / (stride * 560))) * stride;
            while (Math.max(0, last - at)) {
                at = Math.min(last, at + step);
                var next = point(samples, at);
                if (Math.abs(next[0] - prior[0]) + Math.abs(next[1] - prior[1])) {
                    if (!(tool - 5)) {
                        var appended = nodes.push([1, next[0], next[1]]);
                    } else {
                        capsule(nodes, prior, next, width / 2);
                    }
                }
                prior = next;
            }
            if (!nodes.length + !(nodes.length - 1)) {
                nodes = [];
                capsule(nodes, first, first, width / 2);
            }
        }
        return nodes;
    };
    return function(job) {
        var tool = job[4];
        var source = job[5];
        var stride = 11;
        var outline = "";
        if (!(tool - 1)) {
            var result = fit(source, job[3]);
            source = result[0];
            stride = 5;
            outline = result[1];
        }
        var nodes = fitted(source, stride, job[3], tool, outline);
        var brush = !(tool - 1) + !(nodes[0][0] - 4);
        if (!brush) {
            brush = !(nodes[nodes.length - 1][0] - 4);
        }
        var shape = [job[2], job[3] * !brush, !!brush, nodes, "", 0];
        var committed = false;
        if (!(tool - 1)) {
            committed = merge(shape);
        } else {
            committed = insert(shape);
        }
        return committed;
    };
};
