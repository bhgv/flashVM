// Copyright (c) 2026 bhgv
// EN: Decode checked path and legacy library records shared by SVG timelines.
// RU: Читать проверенные контуры и старые записи библиотеки таймлайнов SVG.


// EN: Borrow geometry decoding and return record readers to the scene loader.
// RU: Заимствовать разбор геометрии и вернуть чтение записей загрузчику сцены.
desktopSVGSceneRecordRead = function(model, decode) {
    // EN: Restore one checked path, including paint and optional library reference.
    // RU: Восстановить проверенный контур с оформлением и ссылкой на библиотеку.
    var path = function(words, offset, name, reference) {
        var attributes = words[offset + 3].split(";");
        var format = attributes[0].split(":");
        var joins = format[0];
        if (!joins.indexOf("~")) {
            joins = "";
        }
        var result = [words[offset] * 1, words[offset + 1] * 1, words[offset + 2] * 1,
            decode(words[offset + 4], reference), joins, 0, name, reference];
        if (format[1]) {
            var paint = format[1].split(",");
            result[9] = [paint[0] * 1, paint[1] * 1, paint[2] * 1, paint[3] * 1];
        }
        if (attributes[1]) {
            var pivot = attributes[1].split(",");
            result[11] = [pivot[0] / 2, pivot[1] / 2];
        }
        return result;
    };

    // EN: Read legacy static definitions and MovieClips with a single exposure.
    // RU: Прочитать старые статические определения и MovieClip с одной экспозицией.
    var readAsset = function(state, words, kind) {
        var library = state[0];
        if (!kind.indexOf("B")) {
            model.identity = model.identity + 1;
            library[words[1] * 1 - 1] = [words[2], "b",
                [words[3], words[4] * 1, words[5] * 1, words[6]], model.identity];
        }
        if (!kind.indexOf("V")) {
            var figure = path(words, 3, "", 0);
            var tagged = model.identify([figure]);
            library[words[1] * 1 - 1] = [words[2], "v", figure];
        }
        if (!kind.indexOf("G")) {
            var group = [words[2], "g", [], [0, 0, 1, 1]];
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
        if (!kind.indexOf("U")) {
            var target = library[words[1] * 1 - 1];
            var field = 4;
            if (words[2] == "1") {
                field = 3;
            }
            target[4][field] = words[3];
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

    return [path, readAsset];
};
