// Copyright (c) 2026 bhgv
// EN: Apply union, subtraction or intersection to bounded editable contours.
// RU: Выполнять объединение, вычитание и пересечение редактируемых контуров.


// EN: Install a single-transaction Boolean reducer using copied path geometry.
// RU: Подключить булевы операции как одну правку по копиям геометрии контуров.
desktopSVGBoolean = function(model, kernel) {
    var polygons = kernel[0];
    var coverage = kernel[1];
    var parameters = kernel[2];
    var close = kernel[3];
    var makeGrid = kernel[4];


    // EN: Evaluate union, bottom-minus-others, or all-input intersection.
    // RU: Проверить принадлежность объединению, разности или пересечению.
    var contains = function(inputs, x, y, operation, contact) {
        var found = 0;
        var test = inputs[0];
        var first = test(x, y);
        var at = 1;
        while (Math.max(0, inputs.length - at)) {
            var test = inputs[at];
            found = found + test(x, y);
            at = at + 1;
        }
        if (contact) {
            contact[0] = contact[0] + !!Math.max(0, first + found - 1);
        }
        return !(operation - 0) * !!(first + found) + !(operation - 1) * first * !found +
            !(operation - 2) * !(first + found - inputs.length);
    };


    // EN: Collect sampled edges and close open fills under the SVG fill rule.
    // RU: Собрать отрезки и неявно замкнуть открытые заливки по правилу SVG.
    var append = function(edges, rings) {
        var part = 0;
        while (Math.max(0, rings.length - part) * !Math.max(0, edges.length - 1024)) {
            var points = rings[part][0];
            var a = points[points.length - 1];
            var at = 0;
            while (Math.max(0, points.length - at) * !Math.max(0, edges.length - 1024)) {
                var b = points[at];
                if (Math.abs(a[0] - b[0]) + Math.abs(a[1] - b[1])) {
                    var added = edges.push([a, b]);
                }
                a = b;
                at = at + 1;
            }
            part = part + 1;
        }
    };


    var makeTrace = kernel[5];
    var trace = makeTrace(contains, parameters, close, makeGrid);


    // EN: Combine filled operands within the editable boundary budget. A
    // contact accumulator distinguishes overlapping fills from nearby paths.
    // RU: Объединить заливки в пределах бюджета редактируемых контуров.
    // Счётчик contact отличает перекрытие заливок от соседних контуров.
    var combine = function(shapes, operation, contact) {
        var edges = [];
        var inputs = [];
        var at = 0;
        while (Math.max(0, shapes.length - at) * !Math.max(0, edges.length - 1024)) {
            var rings = polygons(shapes[at][3], false);
            var added = inputs.push(coverage(rings));
            var pieces = append(edges, rings);
            at = at + 1;
        }
        var nodes = false;
        if (!Math.max(0, edges.length - 1024)) {
            nodes = trace(edges, inputs, operation, contact);
        }
        return nodes;
    };


    // EN: Return one union for overlapping anonymous fills, or false for independent paths.
    // RU: Вернуть объединение перекрывающихся безымянных заливок либо false для отдельных путей.
    model.unionFills = function(first, second) {
        var contact = [0];
        var nodes = combine([first, second], 0, contact);
        if (!contact[0] + !nodes.length) {
            nodes = false;
        }
        return nodes;
    };


    // EN: Preserve the bottom operand's appearance and ID, and publish once.
    // RU: Сохранить оформление и ID нижней фигуры, записав результат одной правкой.
    return function(operation) {
        var indices = model.picked();
        var valid = !!Math.max(0, indices.length - 1);
        var inputs = [];
        var list = [];
        var base = false;
        var target = 0;
        var at = 0;
        while (valid * Math.max(0, model.shapes.length - at)) {
            var shape = model.shapes[at];
            if (model.selectionIndex(indices, at) + 1) {
                valid = shape[2] * !shape[7];
                if (valid) {
                    if (!base) {
                        base = shape;
                        target = list.length;
                    }
                    var added = inputs.push(shape);
                }
            } else {
                var kept = list.push(shape);
            }
            at = at + 1;
        }
        if (valid) {
            var nodes = combine(inputs, operation, false);
            if (nodes) {
                var selection = [];
                if (nodes.length) {
                    var result = base.slice();
                    result[3] = nodes;
                    result[4] = "";
                    result[5] = 0;
                    var inserted = list.splice(target, 0, result);
                    selection = [target];
                }
                if (model.commit(list)) {
                    model.select(selection);
                }
            } else {
                model.sceneError = "Could not reconstruct the selected boundaries.";
            }
        } else {
            model.sceneError = "Select two or more filled paths within the Boolean geometry budget.";
        }
    };
};
