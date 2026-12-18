// Copyright (c) 2026 bhgv
// EN: Point classification for a union of brush coverages.
// RU: Проверка попадания точки в объединение следов кисти.


// EN: Bind the angular parameterizer and return a builder for indexed tests
// in the union of the bounded strips, sectors and disks.
// RU: Подключить угловую параметризацию и вернуть построение индекса
// для проверки точки в объединении полос, кольцевых секторов и дисков.
desktopBrushCoverage = function(phase) {
    // EN: Test the three possible swept patches at (x,y). Each polygonal
    // leg supplies a strip, each arc a sector of an annulus, each knot a disk.
    // RU: Проверить след в (x,y). Отрезок даёт полосу, дуга — сектор кольца,
    // узел — диск.
    var covers = function(patch, x, y, radius) {
        var dx = x - patch[1];
        var dy = y - patch[2];
        var distance2 = dx * dx + dy * dy;
        var inside = 0;
        if (!patch[0]) {
            var along = dx * patch[3] + dy * patch[4];
            var across = dx * patch[4] - dy * patch[3];
            inside = !Math.max(0, Math.max(0 - along, along - patch[5])) *
                !Math.max(0, Math.abs(across) - radius);
        } else {
            if (!(patch[0] - 1)) {
                var radial = Math.sqrt(distance2);
                var angle = phase(Math.atan2(dy, dx), patch[4], patch[5]);
                inside = !Math.max(0, Math.max(0 - angle - 1 / 100000000, angle - patch[5])) *
                    !Math.max(0, Math.abs(radial - patch[3]) - radius);
            } else {
                inside = !Math.max(0, distance2 - radius * radius);
            }
        }
        return inside;
    };


    // EN: Index the patches for this stroke. Use the nib radius in containment
    // tests and keep the grid private to the returned function.
    // RU: Индексировать участки этого мазка. Проверять заливку с радиусом
    // кисти, сохраняя сетку внутри возвращаемой функции.
    return function(patches, radius, grid) {
        var insert = grid[0];
        var atPoint = grid[2];
        var count = patches.length;
        var i = 0;
        while (count - i) {
            var indexed = insert(patches[i][6], i);
            i = i + 1;
        }


        // EN: Test (x,y) against the exact patches in its cell.
        // RU: Проверить (x,y) по точной геометрии участков в её ячейке.
        return function(x, y) {
            var candidates = atPoint(x, y);
            var count = candidates.length;
            var inside = 0;
            var at = 0;
            while (!inside * (count - at)) {
                var patch = patches[candidates[at]];
                var box = patch[6];
                if (!Math.max(0, box[0] - x, x - box[2], box[1] - y, y - box[3])) {
                    inside = covers(patch, x, y, radius);
                }
                at = at + 1;
            }
            return inside;
        };
    };
};
