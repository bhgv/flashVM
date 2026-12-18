// Copyright (c) 2026 bhgv
// EN: Compose shared group definitions and project their ordered artwork.
// RU: Собирать общие определения групп и разворачивать их содержимое по порядку.


// EN: Install group geometry on the private model using the existing path bounds.
// RU: Подключить геометрию групп к частной модели через имеющиеся рамки путей.
desktopSVGGroups = function(model, bounds) {
    // EN: Return the content bounds of a nonempty collection of placements.
    // RU: Вернуть рамку непустого набора размещённых объектов.
    model.groupBounds = function(parts) {
        var box = [0, 0, 1, 1];
        if (parts.length) {
            box = bounds(parts[0]);
        }
        var at = 1;
        while (Math.max(0, parts.length - at)) {
            var other = bounds(parts[at]);
            box = [Math.min(box[0], other[0]), Math.min(box[1], other[1]),
                Math.max(box[2], other[2]), Math.max(box[3], other[3])];
            at = at + 1;
        }
        return box;
    };

    // EN: Copy component artwork into a reusable definition with group-local coordinates.
    // RU: Скопировать компоненты в общее определение в координатах группы.
    model.makeGroup = function(name, shapes) {
        var parts = [];
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var shape = shapes[at].slice();
            shape[6] = "";
            shape[8] = 0;
            var added = parts.push(shape);
            at = at + 1;
        }
        return [name, "g", parts, model.groupBounds(parts)];
    };

    // EN: Multiply parent and local transforms, with false denoting identity.
    // RU: Умножить преобразования родителя и компонента, считая false единичным.
    var compose = function(parent, local) {
        var result = local;
        if (parent) {
            result = parent;
            if (local) {
                var a = parent[0];
                var b = parent[1];
                var c = parent[2];
                var d = parent[3];
                result = [a * local[0] + c * local[1], b * local[0] + d * local[1],
                    a * local[2] + c * local[3], b * local[2] + d * local[3],
                    a * local[4] + c * local[5] + parent[4], b * local[4] + d * local[5] + parent[5]];
            }
        }
        return result;
    };

    // EN: Expand one validated definition into ordered leaves for display and SVG.
    // RU: Развернуть проверенное определение в упорядоченные элементы показа и SVG.
    var expand = function(shape, library, parent, output) {
        if (shape[7]) {
            var info = model.describeInstance(shape, library);
            var art = info[0];
            var matrix = compose(parent, info[1]);
            var kind = info[2];
            if (!(kind - 2)) {
                var at = 0;
                while (Math.max(0, art.length - at)) {
                    var added = expand(art[at], library, matrix, output);
                    at = at + 1;
                }
            } else {
                var token = library[shape[7] - 1][3];
                var added = output.push([art, matrix, kind, token]);
            }
        } else {
            var added = output.push([shape, parent, 0, 0]);
        }
    };

    // EN: Return leaf artwork in page units, or in the group's own units for
    // a renderer that can apply its outer transform to the parent MovieClip.
    // RU: Вернуть компоненты в координатах листа или группы, если отрисовщик
    // сам применяет внешнее преобразование к родительскому MovieClip.
    model.paintParts = function(shape, library, local) {
        var parts = [];
        if (local) {
            var group = library[shape[7] - 1][2];
            var at = 0;
            while (Math.max(0, group.length - at)) {
                var expanded = expand(group[at], library, false, parts);
                at = at + 1;
            }
        } else {
            var expanded = expand(shape, library, false, parts);
        }
        return parts;
    };
};
