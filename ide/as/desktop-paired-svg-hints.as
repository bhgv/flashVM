// Copyright (c) 2026 bhgv
// EN: Sample curves and project immutable path changes on the SVG thread.
// RU: Вычислять точки кривых и публиковать изменения контуров в потоке SVG.


// EN: Return bounded node and bounds decorations separately from stored paths.
// RU: Вернуть ограниченные маркеры и рамки отдельно от сохранённых путей.
desktopSVGSelectionHints = function(model, bounds) {
    var hints = [];
    var shape = model.shapes[model.selected];
    if (!!shape * (!(model.tool - 6) + !(model.tool - 7))) {
        var nodeMode = !(model.tool - 7);
        if (nodeMode * !!shape.guide * !(shape.guideNode - model.node)) {
            hints = shape.guide;
        } else {
            var box = bounds(shape);
            var markers = [];
            if (nodeMode) {
                var nodes = shape[3];
                var stride = Math.max(1, Math.ceil(nodes.length / 192));
                var at = 0;
                while (Math.max(0, nodes.length - at)) {
                    var node = nodes[at];
                    var verb = node[0];
                    if (verb - 4) {
                        var record = markers.push(verb, node[1], node[2], node[3] * 1, node[4] * 1,
                            node[5] * 1, node[6] * 1, !(at - model.node));
                    }
                    var next = at + stride;
                    if (Math.max(0, model.node - at) * Math.max(0, next - model.node)) {
                        next = model.node;
                    }
                    at = next;
                }
            }
            var name = shape[6];
            if (!name) {
                name = "";
            }
            hints = [box, markers.join(","), shape[5], name];
            if (nodeMode) {
                shape.guide = hints;
                shape.guideNode = model.node;
            }
        }
    }
    return hints;
};
