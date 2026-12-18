// Copyright (c) 2026 bhgv
// EN: Transform grouped figures and selected nodes from a captured gesture.
// RU: Преобразовывать выделенные фигуры и узлы по снимку жеста.


// EN: Bind the geometry tools to the private model.
// RU: Привязать геометрию к частной модели.
desktopSVGGestureEdits = function(model, geometry) {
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


    // EN: Keep a group translation within the same page limits used for commit.
    // RU: Ограничить перенос группы пределами листа, общими с сохранением.
    var bounded = function(edit, point) {
        if (!(edit[2] - 1) * Math.max(0, edit[7].length - 1)) {
            var box = edit[8];
            var from = edit[1];
            point = [Math.max(from[0] - 4000 - box[0], Math.min(from[0] + 5000 - box[2], point[0])),
                Math.max(from[1] - 2400 - box[1], Math.min(from[1] + 3000 - box[3], point[1]))];
        }
        return point;
    };


    // EN: Commit all transformed objects together using the original selected indices.
    // RU: Сохранить все преобразованные объекты одной правкой по исходным индексам.
    var groupDrag = function(edit, point) {
        var indices = edit[7];
        point = bounded(edit, point);
        var base = edit.slice();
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
    };


    // EN: Return only render IDs and an affine matrix while the button is down.
    // RU: Пока кнопка нажата, вернуть только ID отображения и аффинную матрицу.
    var preview = function(edit, point) {
        var indices = edit[7];
        var ids = [];
        var at = 0;
        while (Math.max(0, indices.length - at)) {
            var added = ids.push(model.shapes[indices[at]][5]);
            at = at + 1;
        }
        var affine = geometry[7][2];
        return [ids, affine(edit, bounded(edit, point))];
    };

    return [nodeChanges, groupDrag, preview];
};
