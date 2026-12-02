// Copyright (c) 2026 bhgv
// EN: Encode and restore authored layers, held frames and shared definitions.
// RU: Записывать и восстанавливать слои, экспозиции и общие определения.


// EN: Return scene reader and writer. The Dis file owner validates the complete
// metadata and canonical SVG preview before this reader receives the source.
// RU: Вернуть чтение и запись сцены. Владелец файла Dis проверяет метаданные
// и канонический предпросмотр SVG до передачи источника этому читателю.
desktopSVGSceneFile = function(model, codec, cover) {
    var open = "  <metadata id=\"flashvm-scene-v1\">\n";
    var close = "</metadata>\n";
    var decode = codec[0];
    var snapshot = codec[2];
    var encode = codec[3];

    // EN: Encode path style and canonical geometry without empty record fields.
    // RU: Записать стиль и каноническую геометрию без пустых полей записи.
    var record = function(shape) {
        var joins = shape[4];
        if (!joins) {
            joins = "~";
        }
        return [shape[0], shape[1], !!shape[2] * 1, joins, encode(shape[3])].join("|");
    };

    // EN: Restore one previously checked path record, including optional library reference.
    // RU: Восстановить проверенную запись контура и необязательную ссылку на определение.
    var path = function(words, offset, name, reference) {
        var joins = words[offset + 3];
        if (!joins.indexOf("~")) {
            joins = "";
        }
        return [words[offset] * 1, words[offset + 1] * 1, words[offset + 2] * 1,
            decode(words[offset + 4]), joins, 0, name, reference];
    };

    // EN: Pack the library before its references and keyframes in increasing order.
    // The local clipboard can omit the cover to avoid copying any image twice.
    // RU: Записать библиотеку перед ссылками, а ключевые кадры по возрастанию.
    // Локальному буферу обмена не нужен предпросмотр с повторной копией изображений.
    var save = function(scene, metadataOnly) {
        var lines = [open];
        var library = scene[1];
        var order = model.assetOrder(library, 0);
        var at = 0;
        while (Math.max(0, order.length - at)) {
            var slot = order[at];
            var art = library[slot - 1];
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
                        var added = lines.push("A|" + reference + "|" + record(child) + "\n");
                        part = part + 1;
                    }
                } else {
                    var added = lines.push("V|" + slot + "|" + art[0] + "|" + record(art[2]) + "\n");
                }
            }
            at = at + 1;
        }
        at = 0;
        while (Math.max(0, scene[0].length - at)) {
            var layer = scene[0][at];
            var added = lines.push("L|" + layer[0] + "|" + (!!layer[1] * 1) + "\n");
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
                    }
                    var added = lines.push("P|" + name + "|" + slot + "|" + record(shape) + link + "\n");
                    index = index + 1;
                }
                key = key + 1;
            }
            at = at + 1;
        }
        var end = lines.push(close);
        if (!metadataOnly) {
            var preview = lines.push(cover(scene));
        }
        return snapshot([], lines.join(""));
    };

    // EN: Return false for a plain SVG, otherwise restore immutable layers and definitions.
    // RU: Вернуть false для обычного SVG либо восстановить неизменяемые слои и определения.
    var load = function(source) {
        var start = source.indexOf(open);
        var scene = false;
        if (start + 1) {
            var layers = [];
            var library = [];
            var lines = source.substring(start + open.length, source.indexOf(close, start)).split("\n");
            var keys = [];
            var shapes = [];
            var group = [];
            var left = 0;
            var at = 0;
            while (Math.max(0, lines.length - at)) {
                var words = lines[at].split("|");
                var kind = words[0];
                if (!kind.indexOf("B")) {
                    model.identity = model.identity + 1;
                    library[words[1] * 1 - 1] = [words[2], "b",
                        [words[3], words[4] * 1, words[5] * 1, words[6]], model.identity];
                }
                if (!kind.indexOf("V")) {
                    library[words[1] * 1 - 1] = [words[2], "v", path(words, 3, "", 0)];
                }
                if (!kind.indexOf("G")) {
                    group = [words[2], "g", [], []];
                    library[words[1] * 1 - 1] = group;
                    left = words[3] * 1;
                }
                if (!kind.indexOf("A")) {
                    var child = path(words, 2, "", words[1] * 1);
                    var added = group[2].push(child);
                    left = left - 1;
                    if (!left) {
                        group[3] = model.groupBounds(group[2]);
                        var tagged = model.identify(group[2]);
                    }
                }
                if (!kind.indexOf("L")) {
                    keys = [];
                    var added = layers.push([words[1], words[2] * 1, keys]);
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
            scene = [layers, library];
        }
        return scene;
    };
    return [load, save];
};
