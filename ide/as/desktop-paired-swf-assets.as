// Copyright (c) 2026 bhgv
// EN: Plan shared vector, image, sprite and button definitions for one SWF.
// RU: Переиспользовать контуры, изображения, спрайты и кнопки в одном SWF.


// EN: Create an export-local dictionary. The writer accepts one logical
// record at a time; model and scene are borrowed, frozen worker-side values.
// RU: Создать таблицу ресурсов экспорта. Запись получает одну логическую
// команду, а модель и сцена заимствуются из неизменного снимка.
desktopSWFAssets = function(model, scene, parts, emit) {
    var shapeTag = parts[0];
    var imageTag = parts[1];
    var records = parts[2];
    var decoder = parts[3];
    var actions = parts[4];
    var writeTimeline = parts[5];
    var makeClipPlan = parts[7];
    var changes = parts[8];
    var debugClips = parts[9];
    var put = records[0];
    var spriteTag = records[1];
    var makeCenters = parts[6];
    var centers = makeCenters();
    var localized = centers[0];
    var centerOf = centers[2];
    var next = 0;
    var vectors = [];
    var assets = [];
    var timelines = [];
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
            var written = emit(shapeTag(id, shape, 0));
        }
        return id;
    };

    // EN: Share the clip's frame plan by library slot. When writing its character
    // ID, rebase placements to this variant's registration point.
    // RU: Переиспользовать план кадров клипа по номеру в библиотеке. При записи
    // данного ресурса сместить размещения к точке регистрации этого варианта.
    var clipTag = function(id, slot, asset, center) {
        var timeline = timelines[slot];
        if (!timeline) {
            var scope = model.assetScene(asset, scene[1], model.movieTiming(scene)[0]);
            var frames = model.movieExtent(scope);


            // EN: Stop sampling when a referenced resource has failed to resolve.
            // RU: Остановить расчёт при ошибке разрешения вложенного ресурса.
            var good = function() {
                return !failed;
            };
            var commands = makeClipPlan(model, scope, frames, actions[slot], placement, writeTimeline, good, changes);
            timeline = [frames, commands];
            timelines[slot] = timeline;
        }
        var chunks = ["T " + id + " " + timeline[0]];
        var commands = timeline[1];
        var at = 0;
        while (!failed * Math.max(0, commands.length - at)) {
            var command = commands[at];
            var record = command[0];
            if (!record) {
                record = put(command[1], command[2], command[3], command[4], center);
            }
            var added = chunks.push(record);
            at = at + 1;
        }
        return chunks.join("\n");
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
                var bytes = imageTag(bitmap, asset[2], decoder);
                if (bytes) {
                    var written = emit(bytes);
                    next = next + 1;
                    id = next;
                    var written = emit(shapeTag(id, asset[2], bitmap));
                } else {
                    failed = true;
                }
            } else {
                if (!asset[1].indexOf("g")) {
                    var bytes = "";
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
                        var written = emit(bytes);
                        if (debugClips) {
                            var label = asset[0].split("\t").join(" ");
                            var role = "Graphics";
                            if (asset[4]) {
                                role = "Clip";
                            }
                            var saved = debugClips.push(id, role, label);
                        }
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
    placement = makePlace(model, scene[1], records, [artwork, definition], create, emit, debugClips);


    // EN: Borrow the definition for a selected clip and frame it in the test stage.
    // RU: Взять определение выбранного клипа и вписать его в сцену проверки.
    var testPlacement = function(slot, center) {
        var asset = scene[1][slot - 1];
        var point = centerOf(asset, center);
        var frame = centers[3];
        return frame(asset, definition(slot, point), point);
    };


    // EN: List linkage names even for clips without stage instances.
    // RU: Перечислить имена линковки, включая клипы без экземпляров на сцене.
    var exports = function() {
        var pairs = [];
        var slot = 1;
        while (!failed * !Math.max(0, slot - scene[1].length)) {
            var asset = scene[1][slot - 1];
            if (asset[4]) {
                var id = definition(slot, centerOf(asset, false));
                var added = pairs.push(id, asset[4][1]);
            }
            slot = slot + 1;
        }
        if (pairs.length) {
            var written = emit("X " + (pairs.length / 2) + " " + pairs.join(" "));
        }
    };

    return [placement, function() {
        return failed;
    }, exports, testPlacement];
};
