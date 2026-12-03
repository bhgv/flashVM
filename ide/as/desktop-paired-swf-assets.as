// Copyright (c) 2026 bhgv
// EN: Intern vector, image, sprite and button characters in one SWF stream.
// RU: Переиспользовать контуры, изображения, спрайты и кнопки в одном SWF.


// EN: Create an export-local dictionary. The writer copies one complete tag
// body at a time; model and scene are borrowed, frozen worker-side values.
// RU: Создать таблицу ресурсов экспорта. Запись получает целое тело одного
// тега, а модель и сцена заимствуются из неизменного снимка.
desktopSWFAssets = function(model, scene, codec, parts, emit) {
    var shapeTag = parts[0];
    var imageTag = parts[1];
    var records = parts[2];
    var decoder = parts[3];
    var actions = parts[4];
    var writeTimeline = parts[5];
    var spriteTag = records[1];
    var buttonTag = records[2];
    var scalar = codec[0];
    var next = 0;
    var vectors = [];
    var assets = [];
    var sprites = [];
    var buttons = [];
    var failed = false;
    var unit = [1, 0, 0, 1, 0, 0];
    var artwork = false;
    var placement = false;

    // EN: Keep an immutable raw path once, irrespective of how often it is placed.
    // RU: Записать неизменный исходный контур один раз для всех его размещений.
    var vector = function(shape) {
        var id = vectors[shape[5]];
        if (!id) {
            next = next + 1;
            id = next;
            if (shape[5]) {
                vectors[shape[5]] = id;
            }
            var written = emit(32, shapeTag(id, shape, 0));
        }
        return id;
    };

    // EN: Collect the exact frame transitions for one MovieClip in a DefineSprite body.
    // RU: Собрать переходы кадров MovieClip в теле DefineSprite.
    var clipTag = function(id, slot, asset) {
        var scope = model.assetScene(asset, scene[1], model.movieTiming(scene)[0]);
        var head = [];
        var encoded = scalar(head, id, 2);
        var encoded = scalar(head, model.movieExtent(scope), 2);
        var chunks = [head];
        var size = head.length;
        var branch = function(tag, bytes) {
            var prefix = [];
            var header = codec[5];
            var written = header(prefix, tag, bytes.length);
            size = size + prefix.length + bytes.length;
            if (Math.max(0, size - 4194304)) {
                failed = true;
            } else {
                var added = chunks.push(prefix, bytes);
            }
        };
        var good = function() {
            return !failed;
        };
        var written = writeTimeline(model, scope, codec, records, actions[slot], placement, branch, good);
        var body = [];
        var at = 0;
        while (!failed * Math.max(0, chunks.length - at)) {
            body = body.concat(chunks[at]);
            at = at + 1;
        }
        return body;
    };

    // EN: Emit a definition once. Composition definitions refer to a validated DAG.
    // RU: Записать определение один раз. Составные символы образуют проверенный DAG.
    var definition = function(slot) {
        var id = assets[slot];
        if (!id) {
            var asset = scene[1][slot - 1];
            if (!asset[1].indexOf("b")) {
                next = next + 1;
                var bitmap = next;
                var bytes = imageTag(scalar, bitmap, asset[2], decoder);
                if (bytes) {
                    var written = emit(21, bytes);
                    next = next + 1;
                    id = next;
                    var written = emit(32, shapeTag(id, asset[2], bitmap));
                } else {
                    failed = true;
                }
            } else {
                if (!asset[1].indexOf("g")) {
                    var bytes = [];
                    if (asset[4]) {
                        next = next + 1;
                        id = next;
                        bytes = clipTag(id, slot, asset);
                    } else {
                        var children = [];
                        var at = 0;
                        while (!failed * Math.max(0, asset[2].length - at)) {
                            var shape = asset[2][at];
                            var child = artwork(shape);
                            if (shape[6]) {
                                child = placement(shape);
                            }
                            var kept = children.push(child);
                            at = at + 1;
                        }
                        next = next + 1;
                        id = next;
                        bytes = spriteTag(id, children);
                    }
                    if (!failed) {
                        var written = emit(39, bytes);
                    }
                    sprites[id] = id;
                } else {
                    id = vector(asset[2]);
                }
            }
            assets[slot] = id;
        }
        return id;
    };

    // EN: Resolve one scene object to a character and its own placement matrix.
    // RU: Преобразовать объект сцены в ресурс и его матрицу размещения.
    artwork = function(shape) {
        var transform = unit;
        var id = 0;
        if (shape[7]) {
            id = definition(shape[7]);
            transform = model.describeInstance(shape, scene[1])[1];
        } else {
            id = vector(shape);
        }
        return [id, transform];
    };

    // EN: Supply a named clip or a button as the root frame placement.
    // RU: Подготовить именованный клип или кнопку для корневого кадра.
    placement = function(shape) {
        var part = artwork(shape);
        var id = part[0];
        if (id * !failed) {
            if (shape[8]) {
                var hops = 0;
                if (shape[10]) {
                    hops = shape[10];
                }
                var key = "button_" + id + "_" + shape[8] + "_" + hops;
                var button = buttons[key];
                if (!button) {
                    next = next + 1;
                    button = next;
                    buttons[key] = button;
                    var written = emit(7, buttonTag(button, id, shape[8], hops));
                }
                part[0] = button;
            } else {
                var sprite = sprites[id];
                if (!sprite) {
                    next = next + 1;
                    sprite = next;
                    sprites[id] = sprite;
                    var written = emit(39, spriteTag(sprite, [[id, unit]]));
                }
                part[0] = sprite;
            }
        }
        var name = "";
        if (shape[6]) {
            name = shape[6];
        }
        var named = part.push(name, part[1].join(","));
        return part;
    };
    // EN: Emit an ExportAssets linkage table even for clips unused on the stage.
    // RU: Записать ExportAssets, включая клипы без экземпляров на сцене.
    var exports = function() {
        var writeName = records[3];
        var bytes = [0, 0];
        var slot = 1;
        while (!failed * !Math.max(0, slot - scene[1].length)) {
            var asset = scene[1][slot - 1];
            if (asset[4]) {
                var id = definition(slot);
                var written = scalar(bytes, id, 2);
                var named = writeName(bytes, asset[4][1]);
                bytes[0] = bytes[0] + 1;
            }
            slot = slot + 1;
        }
        if (bytes[0]) {
            var written = emit(56, bytes);
        }
    };

    return [placement, function() {
        return failed;
    }, exports];
};
