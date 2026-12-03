// Copyright (c) 2026 bhgv
// EN: Pick painted SVG leaves in logical coordinates.
// RU: Определять попадание в нарисованные части SVG на листе.


// EN: Return a topmost path picker for the document and its geometry helpers.
// RU: Вернуть поиск верхней фигуры для документа и его функций геометрии.
desktopSVGPicker = function(model, bounds, geometry) {
    var polygons = geometry[0];
    var inside = geometry[1];
    var contourHit = geometry[2];


    // EN: Test a borrowed path using only the fill and line enabled by the
    // renderer. Scale the line tolerance for a transformed symbol leaf.
    // RU: Проверить контур по заливке и обводке, включённым при отрисовке.
    // Учесть масштаб обводки преобразованного элемента символа.
    var pathHit = function(art, rings, p, radius, scale) {
        var fill = art[2];
        var width = art[1];
        var paint = art[9];
        if (paint) {
            fill = fill * !!paint[1];
            width = width * !!paint[2];
        } else {
            width = width * !fill;
        }
        var hit = false;
        if (fill + width) {
            hit = contourHit(rings, p, fill, radius + width * scale / 2, inside);
        }
        return hit;
    };


    // EN: Check a painted instance leaf in page space so transparent space in
    // the instance's rectangle does not hide another selectable shape.
    // RU: Проверить видимую часть экземпляра на листе, пропуская пустое место
    // внутри его габаритной рамки.
    var painted = function(shape, p, radius) {
        var hit = false;
        if (shape[7]) {
            var parts = model.paintParts(shape, model.scene[1]);
            var at = 0;
            while (!hit * Math.max(0, parts.length - at)) {
                var leaf = parts[at];
                var art = leaf[0];
                var matrix = leaf[1];
                var nodes = art[3];
                if (leaf[2]) {
                    nodes = [[0, 0, 0], [1, art[1], 0], [1, art[1], art[2]], [1, 0, art[2]], [4, 0, 0]];
                    hit = contourHit(polygons(nodes, matrix), p, true, radius, inside);
                } else {
                    var scale = Math.max(Math.sqrt(matrix[0] * matrix[0] + matrix[1] * matrix[1]),
                        Math.sqrt(matrix[2] * matrix[2] + matrix[3] * matrix[3]));
                    hit = pathHit(art, polygons(nodes, matrix), p, radius, scale);
                }
                at = at + 1;
            }
        } else {
            var rings = shape.hitRings;
            if (!rings) {
                rings = polygons(shape[3], false);
                shape.hitRings = rings;
            }
            hit = pathHit(shape, rings, p, radius, 1);
        }
        return hit;
    };


    // EN/RU: Search topmost eligible paint / Найти верхнюю фигуру под указателем.
    var candidate = function(p, radius) {
        var list = model.shapes;
        var at = list.length - 1;
        var found = 0 - 1;
        while (Math.max(0, at + 1) * !(found + 1)) {
            var shape = list[at];
            var box = bounds(shape);
            var padding = radius + shape[1] / 2;
            var outside = Math.max(0, box[0] - padding - p[0]) + Math.max(0, p[0] - box[2] - padding) +
                Math.max(0, box[1] - padding - p[1]) + Math.max(0, p[1] - box[3] - padding);
            if ((!!(model.tool - 7) + !shape[7]) * !outside) {
                if (painted(shape, p, radius)) {
                    found = at;
                }
            }
            at = at - 1;
        }
        return found;
    };


    return candidate;
};
