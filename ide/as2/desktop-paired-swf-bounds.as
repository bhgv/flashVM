// Copyright (c) 2026 bhgv
// EN: Borrow static contours for SWL and materialize nodes only for shape interpolation.
// RU: Заимствовать неизменные контуры для SWL и читать узлы только для интерполяции.


// EN: Supply the export model with bounds and lazy geometry. Keep decoded
// nodes and pixel bounds in the worker's private frozen scene.
// RU: Дать модели экспорта рамки и отложенные узлы. Хранить прочитанные
// узлы и рамки в личном снимке рабочего потока.
desktopSWFBounds = function(files, strings, link, text, transfer, decode, fallback) {
    // EN: Materialize just this path when geometry is explicitly sampled.
    // RU: Прочитать узлы данного контура при вычислении промежуточной геометрии.
    var materialize = function(shape) {
        var nodes = shape[3];
        if (!nodes.length * !!nodes.sourcePath) {
            shape[3] = decode(nodes.sourcePath, true);
        }
    };

    // EN: Reuse the same native bounds pass as DefineShape3 for long paths.
    // RU: Использовать для длинных контуров тот же расчёт рамки, что для DefineShape3.
    var bounds = function(shape) {
        var box = shape.bounds;
        if (!box) {
            var nodes = shape[3];
            if (!nodes.length * !!nodes.sourcePath) {
                var path = nodes.sourcePath + " ;";
                var answer = "";
                if (!Math.max(0, path.length - 32768)) {
                    var reply = files.exec("/ide-link-scene", "G\n" + path);
                    if (reply.length * !reply[0]) {
                        answer = text(reply, strings, 1);
                    }
                } else {
                    var result = link(files, strings, text, transfer, path, 2);
                    if (result[0]) {
                        answer = text(result[0][0], strings, 0);
                    }
                }
                var coords = answer.split(" ");
                if (!(coords.length - 4)) {
                    box = [coords[0] * 1, coords[1] * 1, coords[2] * 1, coords[3] * 1];
                    shape.bounds = box;
                }
            }
            if (!box) {
                var loaded = materialize(shape);
                box = fallback(shape);
            }
        }
        return box;
    };
    return [bounds, materialize];
};
