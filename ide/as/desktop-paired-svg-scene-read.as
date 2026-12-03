// Copyright (c) 2026 bhgv
// EN: Restore checked root and symbol timelines from canonical SVG metadata.
// RU: Восстанавливать проверенные таймлайны сцены и символов из метаданных SVG.


// EN: Return a reader borrowing the model, geometry decoder and exact delimiters.
// RU: Вернуть чтение с заимствованной моделью, разбором геометрии и границами блока.
desktopSVGSceneRead = function(model, decode, open, close, makeRecords) {
    var records = makeRecords(model, decode);
    var path = records[0];
    var readAsset = records[1];

    // EN: Read one checked timeline record. The final fields retain the open track and key.
    // RU: Прочитать проверенную запись таймлайна. Последние поля держат текущий слой и ключ.
    var readTimeline = function(state, words, kind) {
        if (!kind.indexOf("M")) {
            state[4] = [words[1] * 1, words[2] * 1];
        }
        if (!kind.indexOf("S")) {
            state[2][words[1] * 1] = words[2];
        }
        if (!kind.indexOf("N")) {
            var frame = words[1] * 1;
            var labels = state[3];
            while (Math.max(0, frame - labels.length)) {
                var padded = labels.push("");
            }
            labels[frame] = words[2];
        }
        if (!kind.indexOf("L")) {
            state[5] = [];
            var added = state[0].push([words[1], words[2] * 1, state[5], !!(words[3] * 1)]);
        }
        if (!kind.indexOf("K")) {
            state[6] = [];
            var added = state[5].push([words[1] * 1, state[6], words[2] * 1]);
        }
        if (!kind.indexOf("P")) {
            var name = words[1];
            if (!name.indexOf("~")) {
                name = "";
            }
            var shape = path(words, 3, name, words[2] * 1);
            shape[8] = words[8] * 1;
            if (words[9]) {
                shape[10] = words[9] * 1;
                if (!words[9].indexOf("R")) {
                    shape[10] = 0 - 1;
                }
            }
            var added = state[6].push(shape);
            var tagged = model.identify([shape]);
        }
    };

    // EN: Return false for a plain SVG, otherwise restore nested and root timelines.
    // RU: Вернуть false для обычного SVG либо восстановить таймлайны символов и сцены.
    return function(source) {
        var start = source.indexOf(open);
        var result = false;
        if (start + 1) {
            var lines = source.substring(start + open.length, source.indexOf(close, start)).split("\n");
            var library = [];
            var root = [[], library, [], [], [12, 0]];
            var scope = root;
            var assets = [library, [], 0];
            var entry = false;
            var at = 0;
            while (Math.max(0, lines.length - at)) {
                var words = lines[at].split("|");
                var kind = words[0];
                if (!kind.indexOf("T")) {
                    var serial = words[3] * 1;
                    entry = [words[2], "g", [], [0, 0, words[5] * 1, words[6] * 1], [serial, words[4], ""]];
                    scope = [[], library, [], [], [12, 0]];
                    model.clipSerial = Math.max(model.clipSerial, serial);
                } else {
                    if (!kind.indexOf("E")) {
                        library[words[1] * 1 - 1] = model.withClipTimeline(entry, scope);
                        scope = root;
                    } else {
                        var definition = readAsset(assets, words, kind);
                        var frame = readTimeline(scope, words, kind);
                    }
                }
                at = at + 1;
            }
            result = root.slice(0, 5);
        }
        return result;
    };
};
