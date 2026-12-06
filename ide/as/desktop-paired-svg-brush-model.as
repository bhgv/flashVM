// Copyright (c) 2026 bhgv
// EN: Admit a fitted outline or construct circular-nib geometry directly.
// RU: Принять готовый контур или построить геометрию круглой кисти напрямую.


// EN: Bind geometry builders and commit one copied brush or Pen trajectory.
// RU: Подключить построение геометрии и принять одну копию мазка кисти или пера.
desktopSVGBrush = function(decode, insert, capsule, merge) {
    // EN: Rebuild editable SVG nodes from packed commands on this owner.
    // RU: Восстановить редактируемые узлы из упакованных команд у этого владельца.
    var unpack = function(packed) {
        var nodes = [];
        var at = 0;
        while (Math.max(0, packed.length - at)) {
            var word = packed[at];
            var verb = Math.floor(word / 1048576);
            var point = word - 1048576 * verb;
            var y = Math.floor(point / 1001);
            var node = [verb, point - 1001 * y, y];
            at = at + 1;
            if (!(verb - 3)) {
                var first = packed[at];
                var second = packed[at + 1];
                var top = Math.floor(first / 1001);
                var bottom = Math.floor(second / 1001);
                var handles = node.push(first - 1001 * top, top, second - 1001 * bottom, bottom);
                at = at + 2;
            }
            var added = nodes.push(node);
        }
        return nodes;
    };

    var point = function(samples, at, stride, shift) {
        var value = [];
        if (stride) {
            var packed = ("0x" + samples.substr(at, 5)) * 1;
            var row = Math.floor(packed / 1001);
            value = [packed - 1001 * row + shift[0], row + shift[1]];
        } else {
            var packed = samples[at] - 67108864 * Math.floor(samples[at] / 67108864);
            var row = Math.floor(packed / 9001);
            value = [packed - 9001 * row - 4000, row - 2400];
        }
        return value;
    };
    var fitted = function(samples, stride, width, tool, nodes, shift) {
        if (!nodes.length) {
            var unit = Math.max(1, stride);
            var last = samples.length - unit;
            var at = 0;
            var first = point(samples, 0, stride, shift);
            var prior = first;
            if (!(tool - 5)) {
                var move = nodes.push([0, first[0], first[1]]);
            }
            var step = Math.max(1, Math.ceil(last / (unit * 512))) * unit;
            while (Math.max(0, last - at)) {
                at = Math.min(last, at + step);
                var next = point(samples, at, stride, shift);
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

    // EN: Restore the fitting box translation to all used control and end points.
    // RU: Вернуть сдвиг рамки подгонки всем используемым конечным и управляющим точкам.
    var translate = function(nodes, shift) {
        var at = 0;
        while (Math.max(0, nodes.length - at)) {
            var node = nodes[at];
            var pairs = 1 + !(node[0] - 2) + 2 * !(node[0] - 3) - !(node[0] - 4);
            var axis = 1;
            while (Math.max(0, 2 * pairs + 1 - axis)) {
                node[axis] = node[axis] + shift[0];
                node[axis + 1] = node[axis + 1] + shift[1];
                axis = axis + 2;
            }
            at = at + 1;
        }
    };

    return function(job) {
        var tool = job[4];
        var source = job[5];
        var stride = 0;
        var nodes = [];
        var shift = [0, 0];
        var result = job[6];
        if (result) {
            source = result[0];
            stride = 5;
            shift = [result[3], result[4]];
            if (result[1]) {
                if (result[2]) {
                    nodes = unpack(result[1]);
                } else {
                    nodes = decode(result[1]);
                }
                var placed = translate(nodes, shift);
            }
        }
        nodes = fitted(source, stride, job[3], tool, nodes, shift);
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
