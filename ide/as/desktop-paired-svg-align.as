// Copyright (c) 2026 bhgv
// EN: Align selected artwork within its common bounds.
// RU: Выравнивать выделенный рисунок по общей рамке.


// EN: Apply one of six alignment modes to document-owned selected paths.
// RU: Применить один из шести режимов выравнивания к выделенным фигурам.
desktopSVGAlign = function(model, bounds, transform, project, mode) {
    var indices = model.picked();
    if (Math.max(0, indices.length - 1)) {
        var limits = model.selectionBounds(indices);
        var axis = Math.floor(mode / 3);
        var edge = mode - 3 * axis;
        var list = model.shapes.slice();
        var at = 0;
        while (Math.max(0, indices.length - at)) {
            var index = indices[at];
            var art = list[index];
            var box = bounds(art);
            var low = limits[axis] - box[axis];
            var high = limits[axis + 2] - box[axis + 2];
            var delta = Math.round(low + edge * (high - low) / 2);
            var edit = [art, [0, 0], 1, [0, 0], [0, 0]];
            list[index] = transform(edit, [delta * !axis, delta * axis], project, []);
            at = at + 1;
        }
        var applied = model.commit(list);
    } else {
        model.sceneError = "Select at least two objects.";
    }
};
