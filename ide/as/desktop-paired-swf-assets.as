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
    var makeCenters = parts[6];
    var centers = makeCenters();
    var localized = centers[0];
    var centerOf = centers[2];
    var scalar = codec[0];
    var next = 0;
    var vectors = [];
    var assets = [];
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
    var clipTag = function(id, slot, asset, center) {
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
        var place = function(shape) {
            return localized(placement(shape), center);
        };
        var written = writeTimeline(model, scope, codec, records, actions[slot], place, branch, good);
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
    var definition = function(slot, center) {
        var asset = scene[1][slot - 1];
        var key = "asset" + slot;
        if (!!center * !asset[1].indexOf("g")) {
            key = key + "|" + center.join(",");
        }
        var id = assets[key];
        if (!id) {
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
                        bytes = clipTag(id, slot, asset, center);
                    } else {
                        var children = [];
                        var at = 0;
                        while (!failed * Math.max(0, asset[2].length - at)) {
                            var shape = asset[2][at];
                            var child = artwork(shape);
                            if (shape[6]) {
                                child = placement(shape);
                            }
                            var kept = children.push(localized(child, center));
                            at = at + 1;
                        }
                        next = next + 1;
                        id = next;
                        bytes = spriteTag(id, children);
                    }
                    if (!failed) {
                        var written = emit(39, bytes);
                    }
                } else {
                    id = vector(asset[2]);
                }
            }
            assets[key] = id;
        }
        return id;
    };


    // EN: Resolve an unregistered component and its placement in the containing scope.
    // RU: Получить исходный компонент и его матрицу в содержащей области.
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


    // EN: Reserve a new character ID from this export's dictionary.
    // RU: Выдать новый ID ресурса из словаря экспорта.
    var create = function() {
        next = next + 1;
        return next;
    };
    var makePlace = centers[1];
    placement = makePlace(model, scene[1], records, [artwork, definition], create, emit);


    // EN: Borrow the definition for a selected clip and frame it in the test stage.
    // RU: Взять определение выбранного клипа и вписать его в сцену проверки.
    var testPlacement = function(slot, center) {
        var asset = scene[1][slot - 1];
        var point = centerOf(asset, center);
        var frame = centers[3];
        return frame(asset, definition(slot, point), point);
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
                var id = definition(slot, centerOf(asset, false));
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
    }, exports, testPlacement];
};
