// Copyright (c) 2026 bhgv
// EN: Recover rotation centers in both document and symbol coordinates.
// RU: Вычислять центры вращения в координатах документа и символа.


// EN: Install registration helpers on the private model using its path bounds callback.
// RU: Подключить к модели вычисление точки регистрации через функцию рамки пути.
desktopSVGRegistration = function(model, bounds) {
    // EN: Return the authored center, or the center of the supplied bounding box.
    // RU: Вернуть заданный центр или середину переданной габаритной рамки.
    model.rotationCenter = function(shape, box) {
        var pivot = shape[11];
        if (!pivot) {
            pivot = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
        }
        return pivot;
    };


    // EN: Return the local center and the world placement of that center for a borrowed shape.
    // RU: Вернуть центр фигуры в её координатах и матрицу размещения с началом в этом центре.
    model.registration = function(shape, library) {
        var matrix = [1, 0, 0, 1, 0, 0];
        var box = false;
        if (shape[7]) {
            var instance = model.describeInstance(shape, library);
            matrix = instance[1];
            box = instance[3];
        }
        var pivot = model.rotationCenter(shape, bounds(shape));
        var a = matrix[0];
        var b = matrix[1];
        var c = matrix[2];
        var d = matrix[3];
        var determinant = a * d - b * c;
        var local = [0, 0];
        if (Math.max(0, Math.abs(determinant) - 0.00000001)) {
            var x = pivot[0] - matrix[4];
            var y = pivot[1] - matrix[5];
            local = [Math.round(20 * (d * x - c * y) / determinant) / 20,
                Math.round(20 * (a * y - b * x) / determinant) / 20];
            if (!!box * !shape[11]) {
                local = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
            }
            if (shape.sampleCenter) {
                local = shape.sampleCenter;
            }
            matrix = [a, b, c, d, a * local[0] + c * local[1] + matrix[4],
                b * local[0] + d * local[1] + matrix[5]];
        }
        return [local, matrix];
    };


    // EN: Project the left key's local center onto a disposable tween sample.
    // RU: Перенести локальный центр левого ключа на промежуточную фигуру.
    model.sampleRegistration = function(shape, left, library) {
        var local = model.registration(left, library)[0];
        var matrix = model.describeInstance(shape, library)[1];
        var px = matrix[0] * local[0] + matrix[2] * local[1] + matrix[4];
        var py = matrix[1] * local[0] + matrix[3] * local[1] + matrix[5];
        shape.sampleCenter = local; // EN/RU: Exact sample origin / точное начало интерполяции.
        shape[11] = [Math.max(0 - 4000, Math.min(5000, Math.round(2 * px) / 2)),
            Math.max(0 - 2400, Math.min(3000, Math.round(2 * py) / 2))];
    };
};
