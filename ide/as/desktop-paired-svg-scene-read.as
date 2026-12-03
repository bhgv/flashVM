// Copyright (c) 2026 bhgv
// EN: Restore a checked authored SVG snapshot on the document or export worker.
// RU: Восстановить проверенный снимок SVG в потоке документа или экспорта.


// EN: Return a reader borrowing the model, geometry decoder and exact delimiters.
// RU: Вернуть чтение с заимствованной моделью, разбором геометрии и границами блока.
desktopSVGSceneRead = function(model, decode, open, close) {
    // EN: Restore one previously checked path record, including optional library reference.
    // RU: Восстановить проверенную запись контура и необязательную ссылку на определение.
    var path = function(words, offset, name, reference) {
        var format = words[offset + 3].split(":");
        var joins = format[0];
        if (!joins.indexOf("~")) {
            joins = "";
        }
        var result = [words[offset] * 1, words[offset + 1] * 1, words[offset + 2] * 1,
            decode(words[offset + 4]), joins, 0, name, reference];
        if (format[1]) {
            var paint = format[1].split(",");
            result[9] = [paint[0] * 1, paint[1] * 1, paint[2] * 1, paint[3] * 1];
        }
        return result;
    };

    // EN: Read one checked library record. state holds the library, the
    // current group and its remaining child count.
    // RU: Прочитать запись библиотеки. state содержит библиотеку, текущую
    // группу и число её оставшихся компонентов.
    var readAsset = function(state, words, kind) {
        var library = state[0];
        if (!kind.indexOf("B")) {
            model.identity = model.identity + 1;
            library[words[1] * 1 - 1] = [words[2], "b",
                [words[3], words[4] * 1, words[5] * 1, words[6]], model.identity];
        }
        if (!kind.indexOf("V")) {
            library[words[1] * 1 - 1] = [words[2], "v", path(words, 3, "", 0)];
        }
        if (!kind.indexOf("G")) {
            var group = [words[2], "g", [], []];
            library[words[1] * 1 - 1] = group;
            state[1] = group;
            state[2] = words[3] * 1;
        }
        if (!kind.indexOf("A")) {
            var group = state[1];
            var name = "";
            if (words[7]) {
                name = words[7];
            }
            var child = path(words, 2, name, words[1] * 1);
            var added = group[2].push(child);
            state[2] = state[2] - 1;
            if (!state[2]) {
                group[3] = model.groupBounds(group[2]);
                var tagged = model.identify(group[2]);
            }
        }
        if (!kind.indexOf("C")) {
            var clip = library[words[1] * 1 - 1];
            var serial = words[2] * 1;
            var source = words[6];
            if (!source.indexOf("~")) {
                source = "";
            }
            clip[3] = [0, 0, words[4] * 1, words[5] * 1];
            clip[4] = [serial, words[3], source];
            model.clipSerial = Math.max(model.clipSerial, serial);
        }
    };

    // EN: Return false for a plain SVG, otherwise restore immutable layers and definitions.
    // RU: Вернуть false для обычного SVG либо восстановить неизменяемые слои и определения.
    return function(source) {
        var start = source.indexOf(open);
        var scene = false;
        if (start + 1) {
            var layers = [];
            var library = [];
            var actions = [];
            var labels = [];
            var timing = false;
            var lines = source.substring(start + open.length, source.indexOf(close, start)).split("\n");
            var keys = [];
            var shapes = [];
            var assets = [library, [], 0];
            var at = 0;
            while (Math.max(0, lines.length - at)) {
                var words = lines[at].split("|");
                var kind = words[0];
                if (!kind.indexOf("M")) {
                    timing = [words[1] * 1, words[2] * 1];
                }
                if (!kind.indexOf("S")) {
                    actions[words[1] * 1] = words[2];
                }
                if (!kind.indexOf("N")) {
                    var frame = words[1] * 1;
                    while (Math.max(0, frame - labels.length)) {
                        var padded = labels.push("");
                    }
                    labels[frame] = words[2];
                }
                var definition = readAsset(assets, words, kind);
                if (!kind.indexOf("L")) {
                    keys = [];
                    var added = layers.push([words[1], words[2] * 1, keys, !!(words[3] * 1)]);
                }
                if (!kind.indexOf("K")) {
                    shapes = [];
                    var added = keys.push([words[1] * 1, shapes, words[2] * 1]);
                }
                if (!kind.indexOf("P")) {
                    var name = words[1];
                    if (!name.indexOf("~")) {
                        name = "";
                    }
                    var shape = path(words, 3, name, words[2] * 1);
                    shape[8] = words[8] * 1;
                    var added = shapes.push(shape);
                    var tagged = model.identify([shape]);
                }
                at = at + 1;
            }
            scene = [layers, library, actions, labels, timing];
        }
        return scene;
    };
};
