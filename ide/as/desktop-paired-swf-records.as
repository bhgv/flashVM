// Copyright (c) 2026 bhgv
// EN: Emit display-list changes and simple timeline actions as standard SWF tags.
// RU: Записывать изменения списка показа и простые действия тегами SWF.


// EN: Return record encoders borrowing the stream's scalar and bit writers.
// RU: Вернуть запись тегов с заимствованными упаковщиками чисел и битов.
desktopSWFRecords = function(codec) {
    var scalar = codec[0];
    var matrix = codec[4];
    var header = codec[5];

    // EN: Append a checked ASCII name and its SWF string terminator to bytes.
    // RU: Добавить проверенное имя ASCII и его нулевой разделитель SWF в bytes.
    var writeName = function(bytes, name) {
        var at = 0;
        while (Math.max(0, name.length - at)) {
            var added = bytes.push(name.charCodeAt(at));
            at = at + 1;
        }
        var ended = bytes.push(0);
    };

    // EN: Build one PlaceObject2. ID zero emits a matrix move at a retained depth.
    // RU: Собрать PlaceObject2. Нулевой ID меняет матрицу на существующей глубине.
    var place = function(id, depth, transform, name) {
        var bytes = [4 + 2 * !!id + !id + 32 * !!name];
        var encoded = scalar(bytes, depth, 2);
        if (id) {
            var encoded = scalar(bytes, id, 2);
        }
        var encoded = matrix(bytes, transform);
        if (name) {
            var encoded = writeName(bytes, name);
        }
        return bytes;
    };

    // EN: Write children in display order and an optional first-frame script.
    // RU: Записать дочерние фигуры по порядку и необязательный код первого кадра.
    var sprite = function(id, parts, actions) {
        var bytes = [];
        var encoded = scalar(bytes, id, 2);
        var encoded = scalar(bytes, 1, 2);
        var at = 0;
        while (Math.max(0, parts.length - at)) {
            var child = place(parts[at][0], at + 1, parts[at][1], parts[at][2]);
            var encoded = header(bytes, 26, child.length);
            bytes = bytes.concat(child);
            at = at + 1;
        }
        if (actions) {
            var action = header(bytes, 12, actions.length);
            bytes = bytes.concat(actions);
        }
        var closed = header(bytes, 1, 0);
        var closed = header(bytes, 0, 0);
        return bytes;
    };

    // EN: Write a DefineButton release action (GotoFrame followed by Stop).
    // RU: Записать в DefineButton переход с остановкой при отпускании кнопки.
    var button = function(id, child, target, parents) {
        var bytes = [];
        var encoded = scalar(bytes, id, 2);
        var added = bytes.push(15);
        var encoded = scalar(bytes, child, 2);
        var encoded = scalar(bytes, 1, 2);
        var encoded = matrix(bytes, [1, 0, 0, 1, 0, 0]);
        var ended = bytes.push(0);
        if (parents) {
            var path = "/";
            if (Math.max(0, parents)) {
                path = "..";
                var at = 1;
                while (Math.max(0, parents - at)) {
                    path = path + "/..";
                    at = at + 1;
                }
            }
            var opcode = bytes.push(139);
            var length = scalar(bytes, path.length + 1, 2);
            var scope = writeName(bytes, path);
        }
        var added = bytes.push(129, 2, 0);
        var encoded = scalar(bytes, target - 1, 2);
        var added = bytes.push(7, 0);
        return bytes;
    };
    return [place, sprite, button, writeName];
};
