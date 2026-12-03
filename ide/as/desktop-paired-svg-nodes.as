// Copyright (c) 2026 bhgv
// EN: Apply node commands as single immutable changes.
// RU: Применять команды узлов как единые неизменяемые правки.


// EN: Edit the copied node buffer for one toolbar command. Return validity,
// selection, join flags and the replacement array. A refusal discards the copy.
// RU: Выполнить команду над копией узлов. Вернуть статус, выделение, режимы и
// массив результата. При отказе копия отбрасывается.
desktopSVGNodeMutation = function(nodes, index, code, joins, split, cubic, geometry) {
    var valid = false;
    var picked = nodes[index];
    var span = Math.min(nodes.length - 1, index + 1);
    var next = nodes[span];
    var connected = !!(span - index) * next[0] * !!(next[0] - 4);
    if (!(code - 24) * connected) {
        var half = split(picked, next);
        var inserted = nodes.splice(span, 1, half[0], half[1]);
        if (joins) {
            joins = joins.substr(0, span) + "0" + joins.substr(span);
        }
        index = span;
        valid = true;
    }
    if (!(code - 25) * Math.max(0, nodes.length - 2)) {
        if (picked[0]) {
            if (nodes[index - 1][0] + connected) {
                var removed = nodes.splice(index, 1);
                joins = joins.substr(0, index) + joins.substr(index + 1);
                valid = true;
            }
        } else {
            var following = nodes[index + 2];
            if (connected * !!following * !!following[0] * !!(following[0] - 4)) {
                var removed = nodes.splice(index, 2, [0, next[1], next[2]]);
                joins = joins.substr(0, index) + joins.substr(index + 1);
                valid = true;
            }
        }
        index = Math.max(0, index - 1);
    }
    if (!(code - 27) * !next[0] * (span - index)) {
        if (Math.abs(next[1] - picked[1]) + Math.abs(next[2] - picked[2])) {
            nodes[span] = [1, next[1], next[2]];
        } else {
            var removed = nodes.splice(span, 1);
            joins = joins.substr(0, span) + joins.substr(span + 1);
        }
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
        var arms = geometry[0];
        var reflect = geometry[1];
        var join = arms(nodes, index);
        index = join[0];
        var before = join[1];
        var after = join[2];
        var mode = code - 30;
        var aligned = true;
        if (mode * (before + 1) * (after + 1)) {
            var incoming = cubic(nodes[before - 1], nodes[before]);
            var outgoing = cubic(nodes[index], nodes[after]);
            var opposite = reflect(nodes[index], [outgoing[3], outgoing[4]], [incoming[5], incoming[6]], mode);
            aligned = !!opposite;
            if (aligned) {
                incoming = incoming.slice();
                incoming[5] = opposite[0];
                incoming[6] = opposite[1];
                nodes[before] = incoming;
                nodes[after] = outgoing;
            }
        }
        if (aligned) {
            if (!joins) {
                var at = 0;
                while (Math.max(0, nodes.length - at)) {
                    joins = joins + "0";
                    at = at + 1;
                }
            }
            joins = joins.substr(0, index) + mode + joins.substr(index + 1);
            if ((before + 1) * (before - index)) {
                // EN/RU: Store a closed seam's mode only on its Move / Режим шва хранится на Move.
                joins = joins.substr(0, before) + "0" + joins.substr(before + 1);
            }
            valid = true;
        }
    }
    return [valid, index, joins, nodes];
};
