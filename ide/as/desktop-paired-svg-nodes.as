// Copyright (c) 2026 bhgv
// EN: Apply node commands as single immutable changes.
// RU: Применять команды узлов как единые неизменяемые правки.


// EN: Edit the copied node buffer and return validity, selection and join flags.
// RU: Отредактировать копию узлов и вернуть статус, выбор и режимы стыков.
desktopSVGNodeMutation = function(nodes, index, code, joins, split, cubic) {
    var valid = false;
    var picked = nodes[index];
    var span = Math.min(nodes.length - 1, index + 1);
    var next = nodes[span];
    var connected = !!(span - index) * next[0] * !!(next[0] - 4);
    if (!(code - 24) * connected) {
        var half = split(picked, next);
        var inserted = nodes.splice(span, 1, half[0], half[1]);
        index = span;
        joins = "";
        valid = true;
    }
    if (!(code - 25) * Math.max(0, nodes.length - 2)) {
        if (picked[0]) {
            var removed = nodes.splice(index, 1);
        } else {
            if (connected) {
                var removed = nodes.splice(index, 2, [0, next[1], next[2]]);
            }
        }
        index = Math.max(0, index - 1);
        joins = "";
        valid = true;
    }
    if (!(code - 26) * connected * picked[0]) {
        var broken = nodes.splice(span, 0, [0, picked[1], picked[2]]);
        joins = "";
        valid = true;
    }
    if (!(code - 27) * !next[0] * (span - index)) {
        nodes[span] = [1, next[1], next[2]];
        valid = true;
    }
    if (!(code - 28) * connected) {
        nodes[span] = [1, next[1], next[2]];
        valid = true;
    }
    if (!(code - 29) * connected * (next[0] - 3)) {
        nodes[span] = cubic(picked, next);
        valid = true;
    }
    if (Math.max(0, code - 29)) {
        if (!joins) {
            var at = 0;
            while (Math.max(0, nodes.length - at)) {
                joins = joins + "0";
                at = at + 1;
            }
        }
        joins = joins.substr(0, index) + (code - 30) + joins.substr(index + 1);
        valid = true;
    }
    return [valid, index, joins];
};
