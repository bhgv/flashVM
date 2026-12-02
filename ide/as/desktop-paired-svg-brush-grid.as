// Copyright (c) 2026 bhgv
// EN: Index brush bounds by page cell on the geometry thread.
// RU: Индексировать рамки мазка по ячейкам листа в потоке геометрии.


// EN: Create one stroke's index for the given cell size in page units.
// Clamp outside cells to the page border. Exact geometry checks still
// use the original coordinates and decide which candidates can touch.
// RU: Создать индекс мазка для размера ячейки в единицах листа.
// Внешние ячейки свести к краю листа. Кандидаты проверяются
// по исходным координатам.
desktopBrushGrid = function(size) {
    var columns = Math.floor(1000 / size);
    var rows = Math.floor(600 / size);
    var stride = columns + 1;
    var cells = [];
    var empty = [];
    var seen = [];
    var sequence = 0;


    // EN: Map a bounding box expanded by margin to inclusive columns and rows.
    // RU: Перевести рамку с запасом margin в диапазон столбцов и строк.
    var range = function(box, margin) {
        return [
            Math.min(columns, Math.max(0, Math.floor((box[0] - margin) / size))),
            Math.min(rows, Math.max(0, Math.floor((box[1] - margin) / size))),
            Math.min(columns, Math.max(0, Math.floor((box[2] + margin) / size))),
            Math.min(rows, Math.max(0, Math.floor((box[3] + margin) / size)))
        ];
    };


    // EN: Add the caller's numeric item id to every cell touched by box.
    // RU: Добавить числовой номер объекта во все ячейки рамки box.
    var insert = function(box, id) {
        var limits = range(box, 0);
        seen[id] = 0;
        var bottom = limits[3] + 1;
        var y = limits[1];
        while (bottom - y) {
            var start = y * stride;
            var cell = start + limits[0];
            var end = start + limits[2] + 1;
            while (end - cell) {
                var bucket = cells[cell];
                if (!bucket) {
                    bucket = [];
                    cells[cell] = bucket;
                }
                var added = bucket.push(id);
                cell = cell + 1;
            }
            y = y + 1;
        }
    };


    // EN: Return each item id in the cells touched by box plus margin once.
    // Query stamps are private to this index and are reused between calls.
    // RU: Вернуть по одному разу номера из ячеек рамки box с запасом margin.
    // Метки запросов принадлежат индексу и переиспользуются.
    var nearby = function(box, margin) {
        var limits = range(box, margin);
        var candidates = [];
        sequence = sequence + 1;
        var bottom = limits[3] + 1;
        var y = limits[1];
        while (bottom - y) {
            var start = y * stride;
            var cell = start + limits[0];
            var end = start + limits[2] + 1;
            while (end - cell) {
                var bucket = cells[cell];
                if (!bucket) {
                    bucket = empty;
                }
                var count = bucket.length;
                var i = 0;
                while (count - i) {
                    var id = bucket[i];
                    if (seen[id] - sequence) {
                        seen[id] = sequence;
                        var added = candidates.push(id);
                    }
                    i = i + 1;
                }
                cell = cell + 1;
            }
            y = y + 1;
        }
        return candidates;
    };


    // EN: Borrow the read-only candidate ids in the cell containing (x,y).
    // RU: Заимствовать список номеров ячейки (x,y) только для чтения.
    var atPoint = function(x, y) {
        var column = Math.min(columns, Math.max(0, Math.floor(x / size)));
        var row = Math.min(rows, Math.max(0, Math.floor(y / size)));
        var bucket = cells[row * stride + column];
        if (!bucket) {
            bucket = empty;
        }
        return bucket;
    };


    return [insert, nearby, atPoint];
};
