// Copyright (c) 2026 bhgv
// EN: Transform grouped figures and selected nodes from a captured gesture.
// RU: Преобразовывать выделенные фигуры и узлы по снимку жеста.


// EN: Bind the geometry tools to the private model and draft-rectangle constructor.
// RU: Привязать геометрию к частной модели и конструктору черновой рамки.
desktopSVGGestureEdits = function(model, figure, geometry) {
    var transform = geometry[1];
    var project = geometry[2];
    var moveNode = geometry[3];
    var arms = geometry[4];
    var reflect = geometry[5];


    // EN: Move the selected anchors from the same press-time baseline.
    // RU: Переместить выбранные узлы из общего снимка на момент нажатия.
    var nodeChanges = function(edit, point) {
        var changes = moveNode(edit, point, project, arms, reflect);
        var marks = model.anchors;
        if (!(edit[6] - 1) * Math.max(0, marks.length - 1)) {
            var at = 0;
            var single = edit.slice();
            changes = [];
            while (!!changes * Math.max(0, marks.length - at)) {
                single[5] = marks[at];
                var part = moveNode(single, point, project, arms, reflect);
                if (part) {
                    changes = changes.concat(part);
                } else {
                    changes = false;
                }
                at = at + 1;
            }
        }
        return changes;
    };


    // EN: Transform every selected object in one transaction on release. During
    // a drag show the shared transform frame without serializing every path.
    // RU: Преобразовать всё выделение одной правкой при отпускании. При движении
    // показывать общую рамку без сериализации всех контуров.
    var groupDrag = function(edit, point, release) {
        var indices = edit[7];
        var box = model.selectionBounds(indices);
        var from = edit[1];
        if (!(edit[2] - 1)) {
            point = [Math.max(from[0] - 4000 - box[0], Math.min(from[0] + 5000 - box[2], point[0])),
                Math.max(from[1] - 2400 - box[1], Math.min(from[1] + 3000 - box[3], point[1]))];
        }
        var base = edit.slice();
        if (release) {
            var list = model.shapes.slice();
            var at = 0;
            var valid = true;
            while (valid * Math.max(0, indices.length - at)) {
                var index = indices[at];
                base[0] = model.shapes[index];
                if (!(edit[2] - 3) * !base[0][11]) {
                    var original = base[0];
                    base[0] = original.slice();
                    base[0][11] = model.rotationCenter(original, model.selectionBounds([index]));
                }
                list[index] = transform(base, point, project, []);
                valid = !!list[index];
                at = at + 1;
            }
            if (valid) {
                var committed = model.commit(list);
            } else {
                model.sceneError = "Keep the whole selection within the page.";
            }
        } else {
            base[0] = figure(2, [box[0], box[1]], [box[2], box[3]]);
            base[0][0] = 3198719;
            base[0][2] = false;
            model.draft = transform(base, point, project, []);
            if (model.draft) {
                model.draft.outline = true;
            }
        }
    };
    return [nodeChanges, groupDrag];
};
