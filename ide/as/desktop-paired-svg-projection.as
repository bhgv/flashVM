// Copyright (c) 2026 bhgv
// EN: Sample curves and project immutable path changes on the SVG thread.
// RU: Вычислять точки кривых и публиковать изменения контуров в потоке SVG.


// EN: Combine the worker's model, bounds and selection helpers with the path
// encoder and adjacent-exposure factory in readers.
// RU: Связать модель, границы и выделение с кодированием пути и чтением
// соседних экспозиций из readers в потоке документа.
desktopSVGPlan = function(model, bounds, readers, selected) {
    var path = readers[0];
    var makeOnion = readers[1];
    var onion = makeOnion(model);


    // EN: Read one bounded fragment by identity, offset and leaf index.
    // An optional [ticket, side] selects a held preview and its own library.
    // RU: Прочитать часть по ID, смещению и номеру компонента.
    // Необязательные [билет, сторона] выбирают снимок с его библиотекой.
    var shapePart = function(sequence, identity, offset, part, preview) {
        var shapes = [];
        var library = model.scene[1];
        if (preview) {
            var projection = model.onionProjection;
            if (!!projection * !(projection[0] - preview[0])) {
                shapes = projection[preview[1] + 1];
                library = projection[1];
            }
        } else {
            shapes = model.visiblePaths();
        }
        var at = 0;
        var found = false;
        while (!found * Math.max(0, shapes.length - at)) {
            var candidate = shapes[at];
            if (!(candidate[5] - identity)) {
                found = candidate;
            }
            at = at + 1;
        }
        if (!(identity + 1) * !preview) {
            found = model.draft;
        }
        var result = [sequence, "gone", identity];
        if (found) {
            var parent = false;
            var group = !!found[7] * !library[found[7] - 1][1].indexOf("g");
            if (group) {
                parent = model.describeInstance(found, library)[1];
            }
            var parts = model.paintParts(found, library, group);
            var leaf = parts[part];
            if (leaf) {
                var art = leaf[0];
                var transform = leaf[1];
                var image = leaf[2];
                if (image) {
                    var source = art[3];
                    var next = Math.min(source.length, offset + 16384);
                    var token = leaf[3];
                    result = [sequence, "image", identity, source.substring(offset, next),
                        next, !(next - source.length), [token, art[1], art[2]], transform];
                } else {
                    var nodes = art[3];
                    var next = Math.min(nodes.length, offset + 128);
                    var style = [art[0], art[1], art[2], art[9]];
                    if (art[9]) {
                        style[4] = bounds(art);
                    }
                    result = [sequence, "path", identity, path(nodes, offset, next), next, !(next - nodes.length),
                        style, transform];
                }
                var count = result.push(parts.length, parent);
            } else {
                result = [sequence, "blank", identity];
            }
        }
        return result;
    };


    // EN: Copy the editable frame's drawing, tools and timeline for this sequence.
    // RU: Скопировать рисунок, инструменты и таймлайн выбранного кадра для ответа.
    var view = function(sequence) {
        var ids = [];
        var names = [];
        var targets = [];
        var shapes = model.visiblePaths();
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            var id = ids.push(shape[5]);
            var name = shape[6];
            if (!name) {
                name = "";
            }
            var listed = names.push(name);
            var added = targets.push(shape[8]);
            at = at + 1;
        }
        var draft = [];
        var pending = model.draft;
        if (model.penDraft) {
            pending = model.penDraft;
        }
        if (pending) {
            var shape = pending;
            var nodes = shape[3];
            if (!Math.max(0, nodes.length - 48) + !!model.penDraft) {
                draft = [path(nodes, 0, nodes.length), shape[0], shape[1], shape[2], !!shape.outline, shape[9]];
                if (shape[9]) {
                    draft[6] = bounds(shape);
                }
            }
        } else {
            if (Math.max(0, model.chain.length - 1)) {
                draft = [path(model.chain, 0, Math.min(256, model.chain.length)), model.color, 1, false];
            }
        }
        var reply = [sequence, "svg", ids, [model.tool, model.color, model.width, model.fill], model.camera,
            selected(model, bounds), model.change, [draft, model.movingNode]];
        var metadata = reply.push(names, model.timelineView(), targets);
        return reply;
    };
    return [view, shapePart, onion];
};
