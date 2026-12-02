// Copyright (c) 2026 bhgv
// EN: Check complete scene revisions before changing authored paths.
// RU: Проверять полные ревизии сцены до изменения редактируемых путей.


// EN: Install bounds for a borrowed worker model. The projected file includes
// metadata plus the visible first-frame SVG, and must fit the source transport.
// RU: Установить пределы модели. Файл содержит метаданные и видимый первый кадр
// и должен помещаться в канал исходников.
desktopSVGSceneLimits = function(model) {
    // EN: Bound the canonical path encoding, including commands and join modes.
    // RU: Ограничить размер канонического пути с командами и стыками.
    var pathCost = function(shape) {
        return 160 + 35 * shape[3].length;
    };

    // EN: Reserve a named object's ID across layers, including other authored exposures.
    // RU: Проверить занятость ID в других слоях, включая остальные экспозиции.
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

    // EN: Check every keyed layer and asset, budgeting one independent SVG preview.
    // RU: Проверить слои, ключи и ресурсы, учитывая отдельный предпросмотр SVG.
    model.sceneFits = function(scene) {
        var layers = scene[0];
        var library = scene[1];
        var names = [];
        var valid = layers.length * !Math.max(0, layers.length - 8) * !Math.max(0, library.length - 16);
        var cost = 2048;
        var keys = 0;
        var maxObjects = 0;
        var maxNodes = 0;
        var index = 0;
        while (valid * Math.max(0, library.length - index)) {
            var asset = library[index];
            if (asset) {
                cost = cost + 160;
                if (!asset[1].indexOf("b")) {
                    cost = cost + asset[2][3].length;
                } else {
                    cost = cost + pathCost(asset[2]);
                }
            }
            index = index + 1;
        }
        index = 0;
        while (valid * Math.max(0, layers.length - index)) {
            var track = layers[index];
            var frames = track[2];
            var largest = 0;
            var densest = 0;
            keys = keys + frames.length;
            valid = frames.length * !(frames[0][0] - 1) * !Math.max(0, keys - 64);
            var at = 0;
            var previous = 0;
            while (valid * Math.max(0, frames.length - at)) {
                var frame = frames[at];
                var shapes = frame[1];
                valid = Math.max(0, frame[0] - previous) * !Math.max(0, frame[0] - 120);
                previous = frame[0];
                largest = Math.max(largest, shapes.length);
                var nodes = 0;
                var item = 0;
                while (valid * Math.max(0, shapes.length - item)) {
                    var shape = shapes[item];
                    var linked = shape[7];
                    var size = shape[3].length;
                    valid = size * !Math.max(0, size - 4096);
                    var name = shape[6];
                    if (name) {
                        var owner = names["id_" + name];
                        if (!!owner * (owner - index - 1)) {
                            valid = false;
                            model.sceneError = "This ID belongs to another layer.";
                        }
                        names["id_" + name] = index + 1;
                    }
                    var stored = pathCost(shape);
                    var preview = stored;
                    if (linked) {
                        var asset = library[linked - 1];
                        valid = valid * !!asset * !(size - 5);
                        if (asset) {
                            if (!asset[1].indexOf("b")) {
                                preview = 320 + asset[2][3].length;
                            } else {
                                size = asset[2][3].length;
                                preview = pathCost(asset[2]);
                            }
                        }
                    }
                    cost = cost + stored + !at * track[1] * preview;
                    nodes = nodes + size;
                    item = item + 1;
                }
                densest = Math.max(densest, nodes);
                at = at + 1;
            }
            maxObjects = maxObjects + largest;
            maxNodes = maxNodes + densest;
            index = index + 1;
        }
        return !!valid * !Math.max(0, maxObjects - 32) * !Math.max(0, maxNodes - 16384) *
            !Math.max(0, cost - 1048576);
    };
};
