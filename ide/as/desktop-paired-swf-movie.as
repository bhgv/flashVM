// Copyright (c) 2026 bhgv
// EN: Build a bounded SWF 8 movie from the same exposure sampler as the IDE.
// RU: Собирать SWF 8 в пределах лимита из той же выборки кадров, что и в IDE.


// EN: Return an array of byte chunks for one movie, or false on an invalid asset
// or size overflow. All work precedes opening the destination.
// RU: Вернуть части байтов ролика либо false при ошибке ресурса или размера.
// Вся сборка предшествует открытию выходного файла.
desktopSWFMovie = function(model, scene, tools, actions) {
    var makeCodec = tools[0];
    var makeShape = tools[1][0];
    var makeRecords = tools[4];
    var makeDictionary = tools[5];
    var codec = makeCodec();
    var shape = makeShape(codec, tools[2], tools[3], tools[1][1]);
    var records = makeRecords(codec);
    var placed = records[0];
    var writeName = records[3];
    var rect = codec[3];
    var scalar = codec[0];
    var header = codec[5];
    var frames = model.movieExtent(scene);
    var body = [];
    var written = rect(body, [0, 0, 1000, 600]);
    var written = scalar(body, 256 * model.movieTiming(scene)[0], 2);
    var written = scalar(body, frames, 2);
    var chunks = [body];
    var size = 8 + body.length;
    var allowed = true;

    // EN: Append one tag within the four MiB export budget.
    // RU: Добавить тег в пределах бюджета экспорта четыре МиБ.
    var emit = function(tag, bytes) {
        if (allowed) {
            var prefix = [];
            var encoded = header(prefix, tag, bytes.length);
            size = size + prefix.length + bytes.length;
            allowed = !Math.max(0, size - 4194304);
            if (allowed) {
                var added = chunks.push(prefix, bytes);
            }
        }
    };

    var dictionary = makeDictionary(model, scene, codec, [shape, tools[6], records, tools[7], actions.clips], emit);
    var place = dictionary[0];
    var failed = dictionary[1];
    var exports = dictionary[2];
    var written = emit(69, [0, 0, 0, 0]);
    var written = emit(9, [255, 255, 255]);
    var written = exports();
    var previous = [];
    var frame = 1;
    while (allowed * !failed() * !Math.max(0, frame - frames)) {
        var shapes = model.scenePaths(scene, frame);
        var display = [];
        var depth = 1;
        var limit = Math.max(shapes.length, previous.length);
        while (allowed * !failed() * !Math.max(0, depth - limit)) {
            var at = depth - 1;
            var before = previous[at];
            var after = false;
            if (shapes[at]) {
                after = place(shapes[at]);
                display[at] = after;
            }
            var retain = false;
            if (!!before * !!after) {
                retain = !(before[0] - after[0]) * !(before[2].length - after[2].length) *
                    !before[2].indexOf(after[2]);
            }
            if (!!before * !retain) {
                var removed = [];
                var written = scalar(removed, depth, 2);
                var written = emit(28, removed);
            }
            if (after) {
                if (retain) {
                    if (!!before[3].indexOf(after[3]) + Math.abs(before[3].length - after[3].length)) {
                        var written = emit(26, placed(0, depth, after[1], ""));
                    }
                } else {
                    var written = emit(26, placed(after[0], depth, after[1], after[2]));
                }
            }
            depth = depth + 1;
        }
        previous = display;
        var label = scene[3][frame];
        if (label) {
            var bytes = [];
            var encoded = writeName(bytes, label);
            var written = emit(43, bytes);
        }
        if (model.movieStop(scene, frame)) {
            var written = emit(12, [7, 0]);
        }
        if (actions[frame]) {
            var written = emit(12, actions[frame]);
        }
        var written = emit(1, []);
        frame = frame + 1;
    }
    var written = emit(0, []);
    var result = false;
    if (allowed * !failed()) {
        var signature = [70, 87, 83, 8];
        var written = scalar(signature, size, 4);
        result = [signature].concat(chunks);
    }
    return result;
};
