// Copyright (c) 2026 bhgv
// EN: Apply exact selection geometry on the private SVG worker.
// RU: Применять точные размеры и координаты выделения в потоке SVG.


// EN: Install checked numeric edits using the same immutable path transaction as dragging.
// RU: Подключить числовую правку через ту же транзакцию контуров, что и при перетаскивании.
desktopSVGNumeric = function(model, transform, project) {
    // EN/RU: Validate a signed integer / Проверить целое число со знаком.
    var integer = function(text) {
        var digits = "0123456789";
        var at = !text.indexOf("-");
        var valid = !!Math.max(0, text.length - at) * !Math.max(0, text.length - 7);
        while (valid * Math.max(0, text.length - at)) {
            valid = !!(digits.indexOf(text.substr(at, 1)) + 1);
            at = at + 1;
        }
        return valid;
    };


    // EN: Return a checked transform plan for a selection box and numeric edit.
    // RU: Вернуть проверенный план преобразования рамки выделения.
    var plan = function(box, operation, value) {
        var from = [0, 0];
        var fixed = [box[0], box[1]];
        var origin = model.rulerOrigin;
        var target = [(value - box[0] + origin[0]) * !operation + value * !(operation - 2),
            (value - box[1] + origin[1]) * !(operation - 1) + value * !(operation - 3)];
        var mode = 1;
        var error = "";
        if (Math.max(0, operation - 3)) {
            mode = 2;
            from = [box[2], box[3]];
            target = from.slice();
            var axis = operation - 4;
            if (!(from[axis] - fixed[axis]) + !!Math.max(0, 1 - value)) {
                error = "Set a positive size on an axis with nonzero extent.";
            }
            target[axis] = fixed[axis] + value;
            if (!error * (Math.max(0, target[0] - 5000) + Math.max(0, target[1] - 3000))) {
                error = "Keep the whole selection within the page.";
            }
        } else {
            if (Math.max(0, 0 - 4000 - box[0] - target[0]) + Math.max(0, box[2] + target[0] - 5000) +
                Math.max(0, 0 - 2400 - box[1] - target[1]) + Math.max(0, box[3] + target[1] - 3000)) {
                error = "Keep the whole selection within the page.";
            }
        }
        return [error, target, from, fixed, mode];
    };


    // EN: Commit transformed paths together, preserving their identities on failure.
    // RU: Записать преобразованные контуры вместе, сохранив исходные при отказе.
    var commit = function(indices, change) {
        var list = model.shapes.slice();
        var fixed = change[3];
        var edit = [false, change[2], change[4], fixed, fixed, 0 - 1, 1, indices];
        var target = change[1];
        var error = "";
        var at = 0;
        while (!error * Math.max(0, indices.length - at)) {
            var index = indices[at];
            edit[0] = list[index];
            var replacement = transform(edit, target, project, []);
            if (replacement) {
                list[index] = replacement;
            } else {
                error = "Keep the whole selection within the page.";
            }
            at = at + 1;
        }
        if (!error) {
            var accepted = model.commit(list);
            if (!accepted) {
                error = model.sceneError;
            }
        }
        return error;
    };


    // EN: Apply X, Y, ΔX, ΔY, width or height for the displayed selection identity.
    // RU: Применить X, Y, ΔX, ΔY, ширину или высоту для показанного ID выделения.
    model.putGeometry = function(identity, request) {
        var operation = request[0];
        var text = request[1];
        var indices = model.picked();
        var error = "Enter an integer in page units.";
        if (integer(text) * !Math.max(0, 0 - operation) * !Math.max(0, operation - 5)) {
            error = "The selection changed.";
            if (!!indices.length * !(model.shapes[model.selected][5] - identity)) {
                var change = plan(model.selectionBounds(indices), operation, text * 1);
                error = change[0];
                var target = change[1];
                var from = change[2];
                if (!error * (Math.abs(target[0] - from[0]) + Math.abs(target[1] - from[1]))) {
                    error = commit(indices, change);
                }
            }
        }
        return error;
    };
};
