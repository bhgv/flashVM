// Copyright (c) 2026 bhgv
// EN: Connect two selected endpoints of editable open subpaths.
// RU: Соединять выбранные конечные узлы редактируемых открытых подконтуров.


// EN: Join the selected ends on a copied path, preserving curves and join
// modes. Return the new commands and selection, or false for interior anchors.
// RU: Соединить выбранные концы в копии пути, сохраняя кривые и режимы.
// Вернуть команды с выделением либо false для внутренних узлов.
desktopSVGJoinEnds = function(nodes, selected, modes) {
    // EN/RU: Locate an open subpath end / Найти конец открытого подконтура.
    var range = function(index) {
        var first = index;
        var end = index + 1;
        while (Math.max(0, first) * !!nodes[first][0]) {
            first = first - 1;
        }
        while (!!nodes[end] * !!nodes[end][0] * !!(nodes[end][0] - 4)) {
            end = end + 1;
        }
        var match = false;
        if (Math.max(0, end - first - 1) * (!nodes[end] + !nodes[end][0]) *
            (!(index - first) + !(index - end + 1))) {
            match = [first, end, index];
        }
        return match;
    };


    // EN: Reverse borrowed commands, exchanging cubic controls and join digits.
    // RU: Развернуть команды и цифры режимов, поменяв местами ручки кубики.
    var reverse = function(path, digits) {
        var index = path.length - 1;
        var tail = path[index];
        var result = [[0, tail[1], tail[2]]];
        var flags = digits.substr(index, 1);
        while (Math.max(0, index)) {
            var old = path[index];
            var end = path[index - 1];
            var node = [old[0], end[1], end[2]];
            if (!(old[0] - 2)) {
                var added = node.push(old[3], old[4]);
            }
            if (!(old[0] - 3)) {
                var added = node.push(old[5], old[6], old[3], old[4]);
            }
            var added = result.push(node);
            index = index - 1;
            flags = flags + digits.substr(index, 1);
        }
        return [result, flags];
    };

    var a = range(Math.min(selected[0], selected[1]));
    var b = range(Math.max(selected[0], selected[1]));
    var result = false;
    if (!!a * !!b) {
        if (!(a[0] - b[0])) {
            var inserted = nodes.splice(a[1], 0, [4, 0, 0]);
            if (modes) {
                modes = modes.substr(0, a[1]) + "0" + modes.substr(a[1]);
            }
            result = [true, a[0], modes, nodes];
        } else {
            var prefix = nodes.slice(a[0], a[1]);
            var suffix = nodes.slice(b[0], b[1]);
            var left = modes.substring(a[0], a[1]);
            var right = modes.substring(b[0], b[1]);
            if (!(a[2] - a[0])) {
                var flipped = reverse(prefix, left);
                prefix = flipped[0];
                left = flipped[1];
            }
            if (b[2] - b[0]) {
                var flipped = reverse(suffix, right);
                suffix = flipped[0];
                right = flipped[1];
            }
            var tail = prefix[prefix.length - 1];
            var head = suffix[0];
            if (Math.abs(tail[1] - head[1]) + Math.abs(tail[2] - head[2])) {
                suffix[0] = [1, head[1], head[2]];
            } else {
                suffix = suffix.slice(1);
                right = right.substr(1);
            }
            var span = prefix.concat(suffix);
            var path = nodes.slice(0, a[0]).concat(span, nodes.slice(a[1], b[0]), nodes.slice(b[1]));
            if (modes) {
                modes = modes.substr(0, a[0]) + left + right + modes.substring(a[1], b[0]) + modes.substr(b[1]);
            }
            result = [true, a[0] + prefix.length - 1, modes, path];
        }
    }
    return result;
};
