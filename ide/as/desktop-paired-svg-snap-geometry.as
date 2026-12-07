// Copyright (c) 2026 bhgv
// EN: Compare copied contour and box points for worker-side snapping.
// RU: Сравнивать точки контуров и рамок для привязки в потоке документа.


// EN: Provide geometric matching tools without borrowing the document model.
// RU: Вернуть инструменты геометрической привязки без доступа к модели документа.
desktopSVGSnapGeometry = function() {
    // EN: Return the corners and midpoint of a copied bounding box.
    // RU: Вернуть углы и середину полученной габаритной рамки.
    var boxPoints = function(box) {
        return [[box[0], box[1]], [box[0], box[3]], [box[2], box[1]], [box[2], box[3]],
            [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2]];
    };


    // EN: Update the shortest complete point match among the moving anchors.
    // RU: Обновить ближайшее полное совпадение среди перемещаемых опор.
    var match = function(target, anchors, best) {
        var index = 0;
        while (Math.max(0, anchors.length - index)) {
            var x = target[0] - anchors[index][0];
            var y = target[1] - anchors[index][1];
            var distance = x * x + y * y;
            if (Math.max(0, best[2] - distance)) {
                best[0] = x;
                best[1] = y;
                best[2] = distance;
            }
            index = index + 1;
        }
    };


    // EN: Offer one rendered leaf's path endpoints in page coordinates.
    // RU: Проверить конечные точки видимого контура в координатах листа.
    var ends = function(nodes, matrix, anchors, best) {
        var index = 0;
        while (Math.max(0, nodes.length - index)) {
            var node = nodes[index];
            if (node[0] - 4) {
                var at = 1 + 2 * !(node[0] - 2) + 4 * !(node[0] - 3);
                var x = node[at];
                var y = node[at + 1];
                var target = [x, y];
                if (matrix) {
                    target = [matrix[0] * x + matrix[2] * y + matrix[4],
                        matrix[1] * x + matrix[3] * y + matrix[5]];
                }
                match(target, anchors, best);
            }
            index = index + 1;
        }
    };
    return [boxPoints, match, ends];
};
