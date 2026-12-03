// Copyright (c) 2026 bhgv
// EN: Budget root and symbol timelines before accepting a document revision.
// RU: Проверять размеры корневого и вложенных таймлайнов перед записью правки.


// EN: Install snapshot size, paint and name validation on the borrowed model.
// RU: Подключить проверку размеров снимка, отрисовки и имён к модели потока.
desktopSVGSceneLimits = function(model) {
    // EN: Bound canonical path bytes, paint options and optional link fields.
    // RU: Оценить размер канонического контура, оформления и полей ссылки.
    var pathCost = function(shape) {
        return 176 + 35 * shape[3].length;
    };

    // EN: Return one path's [expanded parts, nodes, metadata bytes, SVG bytes].
    // RU: Вернуть [число частей, узлы, байты метаданных, байты SVG] контура.
    var shapeCost = function(shape, metrics) {
        var size = shape[3].length;
        var stored = pathCost(shape);
        var result = false;
        if (size * !Math.max(0, size - 4096)) {
            if (shape[7]) {
                var asset = metrics[shape[7]];
                if (!!asset * !(size - 5)) {
                    result = [asset[0], asset[1], stored, asset[3]];
                }
            } else {
                result = [1, size, stored, stored];
            }
        }
        return result;
    };

    // EN: Fold a key's paths against previously validated definition metrics.
    // RU: Учесть фигуры ключа по метрикам уже проверенных определений.
    var keyCost = function(shapes, metrics, names, layer) {
        var parts = 0;
        var nodes = 0;
        var stored = 16;
        var cover = 0;
        var at = 0;
        var valid = true;
        var inKey = [];
        while (valid * Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            var cost = shapeCost(shape, metrics);
            var name = shape[6];
            valid = !!cost;
            if (name) {
                var slot = "id_" + name;
                var owner = names[slot];
                if (!!inKey[slot] + !!owner * (owner - layer)) {
                    valid = false;
                    model.sceneError = "This ID already belongs to an object in this timeline.";
                }
                names[slot] = layer;
                inKey[slot] = true;
            }
            parts = parts + cost[0];
            nodes = nodes + cost[1];
            stored = stored + cost[2];
            cover = cover + cost[3];
            at = at + 1;
        }
        var result = false;
        if (valid) {
            result = [parts, nodes, stored, cover];
        }
        return result;
    };

    // EN: Check all keys in one scope and budget the largest exposure per track.
    // RU: Проверить все ключи области и оценить наибольшую экспозицию каждой дорожки.
    var timelineCost = function(scene, metrics) {
        var layers = scene[0];
        var names = [];
        var valid = layers.length * !Math.max(0, layers.length - 8);
        var keys = 0;
        var parts = 0;
        var nodes = 0;
        var stored = model.frameSourceCost(scene) + model.frameLabelCost(scene);
        var cover = 0;
        var layer = 0;
        while (valid * Math.max(0, layers.length - layer)) {
            var track = layers[layer];
            var frames = track[2];
            var largest = 0;
            var densest = 0;
            var at = 0;
            var previous = 0;
            keys = keys + frames.length;
            stored = stored + 80;
            valid = frames.length * !(frames[0][0] - 1) * !Math.max(0, keys - 64);
            while (valid * Math.max(0, frames.length - at)) {
                var frame = frames[at];
                var cost = keyCost(frame[1], metrics, names, layer + 1);
                valid = !!cost * Math.max(0, frame[0] - previous) * !Math.max(0, frame[0] - 120);
                if (valid) {
                    largest = Math.max(largest, cost[0]);
                    densest = Math.max(densest, cost[1]);
                    stored = stored + cost[2];
                    cover = cover + !at * track[1] * cost[3];
                }
                previous = frame[0];
                at = at + 1;
            }
            parts = parts + largest;
            nodes = nodes + densest;
            layer = layer + 1;
        }
        var result = false;
        if (valid * !Math.max(0, parts - 32) * !Math.max(0, nodes - 16384)) {
            result = [Math.max(1, parts), Math.max(1, nodes), stored, cover];
        }
        return result;
    };

    // EN: Treat each library definition as a checked timeline or a static image.
    // RU: Проверить каждое определение как таймлайн либо статическое изображение.
    var libraryCost = function(library, order) {
        var metrics = [];
        var stored = 0;
        var valid = true;
        var at = 0;
        while (valid * Math.max(0, order.length - at)) {
            var slot = order[at];
            var entry = library[slot - 1];
            var cost = false;
            if (!entry[1].indexOf("b")) {
                var bytes = entry[2][3].length;
                cost = [1, 5, bytes, 320 + bytes];
            } else {
                cost = timelineCost(model.assetScene(entry, library, 12), metrics);
            }
            if (cost) {
                stored = stored + 256 + cost[2];
            }
            valid = !!cost;
            metrics[slot] = cost;
            at = at + 1;
        }
        return [metrics, stored, valid];
    };

    // EN: Look for a name in another layer of the currently edited timeline.
    // RU: Найти имя в другом слое редактируемого таймлайна.
    model.otherLayerId = function(scene, active, name) {
        var index = 0;
        var found = false;
        while (!found * !!name * Math.max(0, scene[0].length - index)) {
            if (index - active) {
                var keys = scene[0][index][2];
                var at = 0;
                while (!found * Math.max(0, keys.length - at)) {
                    var shapes = keys[at][1];
                    var item = 0;
                    while (!found * Math.max(0, shapes.length - item)) {
                        var id = shapes[item][6];
                        found = !!id * !(id.length - name.length) * !id.indexOf(name);
                        item = item + 1;
                    }
                    at = at + 1;
                }
            }
            index = index + 1;
        }
        return found;
    };

    // EN: Check dependency order, each scope and the single persisted SVG cover.
    // RU: Проверить порядок зависимостей, каждую область и единственный рисунок SVG.
    model.sceneFits = function(scene) {
        var result = false;
        var library = scene[1];
        var order = model.assetOrder(library, 0);
        if (order) {
            var assets = libraryCost(library, order);
            var stage = timelineCost(scene, assets[0]);
            result = !!stage * assets[2] * !Math.max(0, library.length - 16) *
                !Math.max(0, 2048 + assets[1] + stage[2] + stage[3] - 1048576);
        } else {
            model.sceneError = "A group cannot contain itself or a missing symbol.";
        }
        return result;
    };
};
