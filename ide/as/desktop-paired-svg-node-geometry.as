// Copyright (c) 2026 bhgv
// EN: Resolve cubic joins and predict handle motion from borrowed path commands.
// RU: Находить стыки кривых и вычислять движение ручек по исходным командам.


// EN: Return the anchor and adjacent span indices, using -1 for a missing arm.
// An explicit closing span and its Move share one anchor at the seam.
// RU: Вернуть опору и индексы соседних сегментов, -1 при отсутствии сегмента.
// Явный замыкающий сегмент и его Move используют одну общую опору.
desktopSVGNodeArms = function(nodes, index) {
    var before = index;
    var after = index + 1;
    var anchor = nodes[index];
    if (!anchor[0]) {
        before = 0 - 1;
        var end = after;
        while (!!nodes[end] * !!nodes[end][0] * !!(nodes[end][0] - 4)) {
            end = end + 1;
        }
        var tail = nodes[end - 1];
        if (Math.max(0, end - after) * !!nodes[end] * !(nodes[end][0] - 4) *
            !(tail[1] - anchor[1]) * !(tail[2] - anchor[2])) {
            before = end - 1;
        }
    } else {
        if (!!nodes[after] * !(nodes[after][0] - 4)) {
            var first = index - 1;
            while (Math.max(0, first) * !!nodes[first][0]) {
                first = first - 1;
            }
            if (!(nodes[first][1] - anchor[1]) * !(nodes[first][2] - anchor[2])) {
                index = first;
                after = first + 1;
            }
        }
    }
    if (!nodes[after] + !nodes[after][0] + !(nodes[after][0] - 4)) {
        after = 0 - 1;
    }
    return [index, before, after];
};


// EN: Reflect the moving handle across the anchor. Smooth keeps the original
// opposite length, Sym mirrors the moving length. Refuse out-of-page results.
// RU: Отразить подвижную ручку относительно опоры. Smooth сохраняет длину
// второй ручки, Sym зеркалит новую длину. Вернуть false за пределами листа.
desktopSVGReflectHandle = function(anchor, moving, opposite, mode) {
    var dx = moving[0] - anchor[1];
    var dy = moving[1] - anchor[2];
    var length = Math.sqrt(dx * dx + dy * dy);
    var result = opposite;
    if ((mode - 1) + !!length) {
        var ratio = 1;
        if (!(mode - 1)) {
            var ox = opposite[0] - anchor[1];
            var oy = opposite[1] - anchor[2];
            ratio = Math.sqrt(ox * ox + oy * oy) / length;
        }
        var x = Math.round(anchor[1] - dx * ratio);
        var y = Math.round(anchor[2] - dy * ratio);
        result = false;
        if (!(Math.max(0, 0 - 4000 - x) + Math.max(0, x - 5000) + Math.max(0, 0 - 2400 - y) + Math.max(0, y - 3000))) {
            result = [x, y];
        }
    }
    return result;
};


// EN: Calculate the coordinate replacements for a node gesture without writing
// its starting shape. The projection bounds the dragged point. An impossible
// linked edit returns false so a release has no history entry.
// RU: Вычислить замены координат без записи в исходную фигуру жеста. Проекция
// ограничивает перемещаемую точку. Невозможный связанный сдвиг вернёт false.
desktopSVGNodeMotion = function(edit, point, project, arms, reflect) {
    var shape = edit[0];
    var nodes = shape[3];
    var index = edit[5];
    var position = edit[6];
    var node = nodes[index];
    var start = edit[1];
    var moved = project(node[position], node[position + 1], edit, point,
        [index, position], [point[0] - start[0], point[1] - start[1], 1, 0]);
    var changes = [[index, position, moved[0], moved[1]]];
    if (!(position - 1) + !!shape[4] * !(node[0] - 3)) {
        var join = arms(nodes, index - !(position - 3));
        var center = join[0];
        var before = join[1];
        var after = join[2];
        var seam = !!(before + 1) * !!(center - before);
        var mode = 0;
        if (shape[4]) {
            mode = shape[4].substr(center, 1) * 1;
            if (!mode * seam) {
                mode = shape[4].substr(before, 1) * 1;
            }
        }
        var linked = mode * !!(before + 1) * !!(after + 1) *
            !(nodes[before][0] - 3) * !(nodes[after][0] - 3);
        if (!(position - 1)) {
            if (seam) {
                var duplicate = before;
                if (index - center) {
                    duplicate = center;
                }
                var added = changes.push([duplicate, 1, moved[0], moved[1]]);
            }
            if (linked) {
                var dx = moved[0] - node[1];
                var dy = moved[1] - node[2];
                var left = [nodes[before][5] + dx, nodes[before][6] + dy];
                var right = [nodes[after][3] + dx, nodes[after][4] + dy];
                if (Math.max(0, 0 - 4000 - left[0]) + Math.max(0, left[0] - 5000) +
                    Math.max(0, 0 - 2400 - left[1]) + Math.max(0, left[1] - 3000) +
                    Math.max(0, 0 - 4000 - right[0]) + Math.max(0, right[0] - 5000) +
                    Math.max(0, 0 - 2400 - right[1]) + Math.max(0, right[1] - 3000)) {
                    changes = false;
                } else {
                    var added = changes.push([before, 5, left[0], left[1]], [after, 3, right[0], right[1]]);
                }
            }
        } else {
            if (linked) {
                var partner = after;
                var component = 3;
                if (!(position - 3)) {
                    partner = before;
                    component = 5;
                }
                var other = nodes[partner];
                var opposite = reflect(nodes[center], moved, [other[component], other[component + 1]], mode);
                if (opposite) {
                    var added = changes.push([partner, component, opposite[0], opposite[1]]);
                } else {
                    changes = false;
                }
            }
        }
    }
    return changes;
};
