// Copyright (c) 2026 bhgv
// EN: Encode and restore authored layers, held frames and shared definitions.
// RU: Записывать и восстанавливать слои, экспозиции и общие определения.


// EN: Return scene reader and writer. The Dis file owner validates the complete
// metadata and canonical SVG preview before this reader receives the source.
// RU: Вернуть чтение и запись сцены. Владелец файла Dis проверяет метаданные
// и канонический предпросмотр SVG до передачи источника этому читателю.
desktopSVGSceneFile = function(model, codec, cover, readers) {
    var makeRead = readers[0];
    var open = "  <metadata id=\"flashvm-scene-v1\">\n";
    var close = "</metadata>\n";
    var snapshot = codec[2];
    var encode = codec[3];

    // EN: Encode path style and canonical geometry without empty record fields.
    // RU: Записать стиль и каноническую геометрию без пустых полей записи.
    var record = function(shape) {
        var joins = shape[4];
        if (!joins) {
            joins = "~";
        }
        if (shape[9]) {
            joins = joins + ":" + shape[9].join(",");
        }
        if (shape[11]) {
            var pivot = shape[11];
            joins = joins + ";" + (pivot[0] * 2) + "," + (pivot[1] * 2);
        }
        return [shape[0], shape[1], !!shape[2] * 1, joins, encode(shape[3])].join("|");
    };

    // EN: Write timing, actions and labels before a timeline's layer records.
    // RU: Записать темп, код и метки перед дорожками таймлайна.
    var metadata = function(lines, scene, clip) {
        var timing = model.movieTiming(scene);
        if (clip) {
            timing = [12, timing[1]];
        }
        if (!!(timing[0] - 12) + timing[1]) {
            var added = lines.push("M|" + timing[0] + "|" + timing[1] + "\n");
        }
        var frames = model.actionFrames(scene);
        var action = 0;
        while (Math.max(0, frames.length - action)) {
            var frame = frames[action];
            var added = lines.push("S|" + frame + "|" + scene[2][frame] + "\n");
            action = action + 1;
        }
        var labels = scene[3];
        var frame = 1;
        while (Math.max(0, labels.length - frame)) {
            if (labels[frame]) {
                var added = lines.push("N|" + frame + "|" + labels[frame] + "\n");
            }
            frame = frame + 1;
        }
    };

    // EN: Write the exact same layer and key records in every timeline scope.
    // RU: Записать одинаковые записи слоёв и ключей во всех областях.
    var layers = function(lines, scene) {
        var at = 0;
        while (Math.max(0, scene[0].length - at)) {
            var layer = scene[0][at];
            var lock = "";
            if (layer[3]) {
                lock = "|1";
            }
            var added = lines.push("L|" + layer[0] + "|" + (!!layer[1] * 1) + lock + "\n");
            var key = 0;
            while (Math.max(0, layer[2].length - key)) {
                var frame = layer[2][key];
                var flags = "";
                if (frame[2]) {
                    flags = "|" + frame[2];
                }
                var added = lines.push("K|" + frame[0] + flags + "\n");
                var index = 0;
                while (Math.max(0, frame[1].length - index)) {
                    var shape = frame[1][index];
                    var name = shape[6];
                    if (!name) {
                        name = "~";
                    }
                    var slot = shape[7] * 1;
                    if (!slot) {
                        slot = 0;
                    }
                    var link = "";
                    if (shape[8]) {
                        link = "|" + shape[8];
                        var hops = shape[10];
                        if (hops) {
                            var target = "" + hops;
                            if (!(hops + 1)) {
                                target = "R";
                            }
                            link = link + "|" + target;
                        }
                    }
                    var added = lines.push("P|" + name + "|" + slot + "|" + record(shape) + link + "\n");
                    index = index + 1;
                }
                key = key + 1;
            }
            at = at + 1;
        }
    };

    // EN: Pack nondefault timing and frame metadata before library and layer keys.
    // The local clipboard can omit the cover to avoid copying any image twice.
    // RU: Записать настройки темпа и метаданные кадров, затем библиотеку и ключи.
    // Локальному буферу обмена не нужен предпросмотр с повторной копией изображений.
    var save = function(scene, metadataOnly) {
        var lines = [open];
        var settings = metadata(lines, scene, false);
        var library = scene[1];
        var order = model.assetOrder(library, 0);
        var at = 0;
        while (Math.max(0, order.length - at)) {
            var slot = order[at];
            var art = library[slot - 1];
            if (art[5]) {
                var info = art[4];
                var added = lines.push("T|" + slot + "|" + art[0] + "|" + info[0] + "|" + info[1] +
                    "|" + art[3][2] + "|" + art[3][3] + "\n");
                var scope = model.assetScene(art, library, 12);
                var fields = metadata(lines, scope, true);
                var content = layers(lines, scope);
                var added = lines.push("E|" + slot + "\n");
            } else {
                if (!art[1].indexOf("b")) {
                    var added = lines.push("B|" + slot + "|" + art[0] + "|" + art[2].join("|") + "\n");
                } else {
                    if (!art[1].indexOf("g")) {
                        var added = lines.push("G|" + slot + "|" + art[0] + "|" + art[2].length + "\n");
                        var part = 0;
                        while (Math.max(0, art[2].length - part)) {
                            var child = art[2][part];
                            var reference = 0;
                            if (child[7]) {
                                reference = child[7];
                            }
                            var name = "";
                            if (child[6]) {
                                name = "|" + child[6];
                            }
                            var added = lines.push("A|" + reference + "|" + record(child) + name + "\n");
                            part = part + 1;
                        }
                        var info = art[4];
                        if (info) {
                            var source = "~";
                            if (info[2]) {
                                source = info[2];
                            }
                            var added = lines.push("C|" + slot + "|" + info[0] + "|" + info[1] + "|" +
                                art[3][2] + "|" + art[3][3] + "|" + source + "\n");
                        }
                    } else {
                        var added = lines.push("V|" + slot + "|" + art[0] + "|" + record(art[2]) + "\n");
                    }
                }
            }
            var scripts = art[4];
            if (scripts && scripts[3]) {
                var added = lines.push("U|" + slot + "|1|" + scripts[3] + "\n");
            }
            if (scripts && scripts[4]) {
                var added = lines.push("U|" + slot + "|3|" + scripts[4] + "\n");
            }
            at = at + 1;
        }
        var art = layers(lines, scene);
        var end = lines.push(close);
        if (!metadataOnly) {
            var preview = lines.push(cover(scene));
        }
        return snapshot([], lines.join(""));
    };

    var load = makeRead(model, codec[0], open, close, readers[1]);
    return [load, save];
};
