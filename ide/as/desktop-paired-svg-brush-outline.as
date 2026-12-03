// Copyright (c) 2026 bhgv
// EN: Assemble exposed edge intervals into closed, editable SVG rings.
// RU: Собрать открытые интервалы границ в замкнутые редактируемые кольца SVG.


// EN: Join directed fragments using nearby(box,margin) to find starts.
// Keep fill on the left and pass each closed ring to writeRing. Return no
// outline if a ring cannot close before rounding onto the document grid.
// RU: Соединить направленные фрагменты с поиском начал nearby(box,margin).
// Сохранить заливку слева и передать замкнутые кольца в writeRing.
// Незамкнутые кольца до округления дают пустой результат.
desktopBrushOutline = function(fragments, writeRing, nearby) {
    var turn = 2 * Math.PI;
    var epsilon = 1 / 50000;


    // EN: Test whether two positions belong to the same unrounded vertex.
    // RU: Проверить принадлежность двух положений одной дробной вершине.
    var same = function(a, b) {
        var distance = Math.max(Math.abs(a[0] - b[0]), Math.abs(a[1] - b[1]));
        return !Math.max(0, distance - epsilon);
    };


    var nodes = [];
    var valid = true;
    var count = fragments.length;
    var first = 0;
    while (valid * (count - first)) {
        var seed = fragments[first];
        if (seed) {
            fragments[first] = false;
            var path = [seed];
            var end = seed[4];
            while (valid * !same(seed[3], end)) {
                var back = Math.atan2(0 - end[3], 0 - end[2]);
                var closest = turn + 1;
                var next = 0 - 1;
                var candidates = nearby([end[0], end[1], end[0], end[1]], epsilon);
                var size = candidates.length;
                var at = 0;
                while (size - at) {
                    var i = candidates[at];
                    var item = fragments[i];
                    if (item) {
                        if (same(end, item[3])) {
                            var start = item[3];
                            var angle = back - Math.atan2(start[3], start[2]);
                            angle = angle - turn * Math.floor((angle + 1 / 10000000) / turn);
                            if (Math.max(0, closest - angle) + !(closest - angle) * Math.max(0, next - i)) {
                                closest = angle;
                                next = i;
                            }
                        }
                    }
                    at = at + 1;
                }
                valid = next + 1;
                if (valid) {
                    var chosen = fragments[next];
                    var added = path.push(chosen);
                    fragments[next] = false;
                    end = chosen[4];
                }
            }
            if (valid) {
                var written = writeRing(nodes, path);
            }
        }
        first = first + 1;
    }
    var outline = false;
    // EN/RU: Bound the serialized numeric array / Ограничить перенос числового массива.
    if (valid * nodes.length * !Math.max(0, nodes.length - 2048)) {
        outline = nodes;
    }
    return outline;
};
