// Copyright (c) 2026 bhgv
// EN: Fuse compatible fills at insertion while preserving paint order.
// RU: Объединять совместимые заливки при вставке с сохранением порядка.


// EN: Fuse overlapping opaque fills on one editable layer. Preserve paint
// order, named objects, symbol instances and independently styled strokes.
// RU: Объединять перекрывающиеся непрозрачные заливки редактируемого слоя.
// Сохранять порядок, имена фигур, экземпляры и независимо оформленные обводки.
desktopSVGMergeFills = function(bounds, unite) {
    // EN: Admit ordinary filled paths whose outline uses the same opaque ink.
    // RU: Принять обычную заливку с обводкой той же непрозрачной краской.
    var solid = function(shape) {
        var plain = shape[2] * !shape[6] * !shape[7] * !shape[8];
        var style = shape[9];
        if (style) {
            plain = plain * !(style[1] - 100) * !(style[3] + 1) *
                (!shape[1] + !!shape[1] * !(style[0] - shape[0]) * !(style[2] - 100));
        }
        return plain;
    };


    // EN: Include shared borders in the search for overlapping candidates.
    // RU: Учитывать общие границы при поиске перекрывающихся фигур.
    var intersects = function(a, b) {
        var x = Math.max(a[0] - b[2], b[0] - a[2]);
        var y = Math.max(a[1] - b[3], b[1] - a[3]);
        return !(Math.max(0, x) + Math.max(0, y));
    };


    // EN: Return a replacement list without editing the borrowed source shapes.
    // RU: Вернуть новый список, не изменяя заимствованные исходные фигуры.
    return function(list, shape) {
        var taken = [];
        var newest = shape;
        var at = list.length;
        var eligible = solid(shape);
        while (eligible * at) {
            at = at - 1;
            var old = list[at];
            if (!taken[at] * solid(old) * !(old[0] - newest[0]) *
                (!(old[1] - newest[1]) + !Math.max(0, Math.max(old[1], newest[1]) - 1))) {
                var previous = bounds(old);
                if (intersects(previous, bounds(newest))) {
                    var clear = true;
                    var index = at + 1;
                    while (clear * Math.max(0, list.length - index)) {
                        if (!taken[index]) {
                            clear = !intersects(previous, bounds(list[index]));
                        }
                        index = index + 1;
                    }
                    if (clear) {
                        var nodes = unite(old, newest);
                        if (nodes) {
                            newest = [shape[0], Math.max(old[1], newest[1]), true, nodes, "", 0];
                            taken[at] = true;
                            at = list.length;
                        }
                    }
                }
            }
        }
        var next = [];
        at = 0;
        while (Math.max(0, list.length - at)) {
            if (!taken[at]) {
                var kept = next.push(list[at]);
            }
            at = at + 1;
        }
        var added = next.push(newest);
        return next;
    };
};
