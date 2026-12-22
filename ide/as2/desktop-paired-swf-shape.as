// Copyright (c) 2026 bhgv
// EN: Supply shape geometry and paint to the SWL scene plan.
// RU: Передавать геометрию и оформление фигуры в план сцены SWL.


// EN: Return a planner borrowing the canonical path writer for sampled paths.
// RU: Вернуть сборщик плана с записью канонических контуров для вычисленных фигур.
desktopSWFShape = function(encode) {
    // EN: Preserve the frozen source when this is an unchanged path. Synthetic
    // tween samples carry new node arrays and are serialized from their points.
    // RU: Повторно использовать неизменный контур снимка. Вычисленные
    // промежуточные кадры сериализовать из их нового массива узлов.
    return function(id, art, bitmap) {
        var record = "B " + id + " " + bitmap + " " + art[1] + " " + art[2];
        if (!bitmap) {
            var style = art[9];
            var fill = art[0];
            var stroke = art[0];
            var alpha = 255;
            var opacity = 255;
            var gradient = 0 - 1;
            var stroked = !art[2];
            if (style) {
                stroke = style[0];
                alpha = Math.round(style[1] * 255 / 100);
                opacity = Math.round(style[2] * 255 / 100);
                gradient = style[3];
                stroked = !!art[1];
            }
            if (!stroked) {
                stroke = 0 - 1;
            }
            if (!art[2]) {
                fill = 0 - 1;
            }
            var path = art[3].sourcePath;
            if (!path) {
                path = encode(art[3]);
            }
            var command = "S";
            if (art[2] && path.indexOf("M", 1) >= 0) {
                command = "W";
            }
            var fields = [command, id, fill, alpha, gradient, stroke, opacity, art[1]];
            record = fields.join(" ") + " " + path + " ;";
        }
        return record;
    };
};
