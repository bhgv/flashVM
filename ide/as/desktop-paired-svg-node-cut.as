// Copyright (c) 2026 bhgv
// EN: Open a contour at a chosen anchor without changing its drawn spans.
// RU: Разомкнуть контур в выбранной опоре, сохраняя нарисованные сегменты.


// EN: Return the replacement path, modes and selected anchor for a cut, or
// false at an open endpoint. Unchanged commands are shared with the old path.
// RU: Вернуть новый путь, режимы и выделение после разреза либо false на конце
// открытого контура. Неизменённые команды используются совместно.
desktopSVGNodeCut = function(nodes, index, joins) {
    var first = index;
    while (nodes[first][0]) {
        first = first - 1;
    }
    var end = index + 1;
    while (!!nodes[end] * !!nodes[end][0] * !!(nodes[end][0] - 4)) {
        end = end + 1;
    }
    var closed = !!nodes[end] * !(nodes[end][0] - 4);
    var picked = nodes[index];
    var result = false;
    if (closed) {
        var start = nodes[first];
        var tail = nodes[end - 1];
        var duplicate = !(start[1] - tail[1]) * !(start[2] - tail[2]);
        if (duplicate * !(index - end + 1)) {
            index = first;
            picked = start;
        }
        var rotated = [[0, picked[1], picked[2]]];
        rotated = rotated.concat(nodes.slice(index + 1, end));
        var modes = "";
        if (joins) {
            modes = "0" + joins.substring(index + 1, end);
        }
        if (!duplicate) {
            // EN/RU: Materialize the old Z edge as a line / Явно записать прежнюю сторону Z.
            var edge = rotated.push([1, start[1], start[2]]);
            if (joins) {
                modes = modes + joins.substr(first, 1);
            }
        } else {
            if (!!joins * (index - first)) {
                var mode = joins.substr(first, 1);
                if (mode * 1) {
                    modes = modes.substr(0, modes.length - 1) + mode;
                }
            }
        }
        rotated = rotated.concat(nodes.slice(first + 1, index + 1));
        if (joins) {
            modes = modes + joins.substring(first + 1, index + 1);
            joins = joins.substr(0, first) + modes.substr(0, modes.length - 1) + "0" + joins.substr(end + 1);
        }
        var path = nodes.slice(0, first).concat(rotated, nodes.slice(end + 1));
        result = [true, first, joins, path];
    } else {
        if ((index - first) * (end - index - 1)) {
            var inserted = nodes.splice(index + 1, 0, [0, picked[1], picked[2]]);
            if (joins) {
                joins = joins.substr(0, index) + "00" + joins.substr(index + 1);
            }
            result = [true, index, joins, nodes];
        }
    }
    return result;
};
