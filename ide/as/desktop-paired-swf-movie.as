// Copyright (c) 2026 bhgv
// EN: Build a bounded SWF 8 movie from the same exposure sampler as the IDE.
// RU: Собирать SWF 8 в пределах лимита из той же выборки кадров, что и в IDE.


// EN: Return an array of byte chunks for one movie, or false on an invalid asset
// or size overflow. All work precedes opening the destination.
// RU: Вернуть части байтов ролика либо false при ошибке ресурса или размера.
// Вся сборка предшествует открытию выходного файла.
desktopSWFMovie = function(model, scene, tools, actions, focus) {
    var makeCodec = tools[0];
    var makeShape = tools[1][0];
    var makeRecords = tools[4];
    var makeDictionary = tools[5];
    var codec = makeCodec();
    var shape = makeShape(codec, tools[2], tools[3], tools[1][1]);
    var records = makeRecords(codec);
    var writeTimeline = tools[8];
    var rect = codec[3];
    var scalar = codec[0];
    var header = codec[5];
    var output = scene;
    var blocks = actions;
    var fps = model.movieTiming(scene)[0];
    var slot = focus[0];
    var selected = !!slot * !!scene[1][slot - 1][4];
    if (selected) {
        output = model.assetScene(scene[1][slot - 1], scene[1], fps);
    }
    var frames = model.movieExtent(output);
    var body = [];
    var written = rect(body, [0, 0, 1000, 600]);
    var written = scalar(body, 256 * fps, 2);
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

    var dictionary = makeDictionary(model, scene, codec,
        [shape, tools[6], records, tools[7], actions.clips, writeTimeline, tools[9]], emit);
    var place = dictionary[0];
    var failed = dictionary[1];
    var exports = dictionary[2];
    var written = emit(69, [0, 0, 0, 0]);
    var written = emit(9, [255, 255, 255]);
    var written = exports();
    var good = function() {
        return allowed * !failed();
    };
    if (selected) {
        var show = dictionary[3];
        var child = show(slot, focus[1]);
        var put = records[0];
        var written = emit(26, put(child[0], 1, child[1], "testClip"));
        var at = 0;
        while (Math.max(0, frames - at)) {
            var written = emit(1, []);
            at = at + 1;
        }
        var written = emit(0, []);
    } else {
        var written = writeTimeline(model, output, codec, records, blocks, place, emit, good);
    }
    var result = false;
    if (allowed * !failed()) {
        var signature = [70, 87, 83, 8];
        var written = scalar(signature, size, 4);
        result = [signature].concat(chunks);
    }
    return result;
};
