// Copyright (c) 2026 bhgv
// EN: Sample curves and project immutable path changes on the SVG thread.
// RU: Вычислять точки кривых и публиковать изменения контуров в потоке SVG.


// EN: Project ordered path identities, view state and bounded drawing fragments.
// RU: Подготовить упорядоченные ID путей, вид и ограниченные части рисунка.
desktopSVGPlan = function(model, bounds, path, selected) {
    var shapePart = function(sequence, identity, offset, part) {
        var shapes = model.visiblePaths();
        var at = 0;
        var found = false;
        while (!found * Math.max(0, shapes.length - at)) {
            var candidate = shapes[at];
            if (!(candidate[5] - identity)) {
                found = candidate;
            }
            at = at + 1;
        }
        if (!(identity + 1)) {
            found = model.draft;
        }
        var result = [sequence, "gone", identity];
        if (found) {
            var library = model.scene[1];
            var parent = false;
            var group = !!found[7] * !library[found[7] - 1][1].indexOf("g");
            if (group) {
                parent = model.describeInstance(found, library)[1];
            }
            var parts = model.paintParts(found, library, group);
            var leaf = parts[part];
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
                result = [sequence, "path", identity, path(nodes, offset, next), next, !(next - nodes.length),
                    [art[0], art[1], art[2]], transform];
            }
            var count = result.push(parts.length, parent);
        }
        return result;
    };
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
        if (model.draft) {
            var shape = model.draft;
            var nodes = shape[3];
            if (!Math.max(0, nodes.length - 48)) {
                draft = [path(nodes, 0, nodes.length), shape[0], shape[1], shape[2]];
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
    return [view, shapePart];
};
