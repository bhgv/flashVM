// Copyright (c) 2026 bhgv
// EN: Apply ordered layer and keyframe edits to a worker-owned scene.
// RU: Выполнять правки слоёв и ключевых кадров в потоке сцены.


// EN: Compose layer and key reducers on the worker model with the supplied
// key retiming factory. Commands receive the current scene and copied arguments.
// RU: Собрать обработчики слоёв и ключей модели с переданной фабрикой переноса.
// Команды получают текущую сцену и скопированные аргументы.
desktopSVGLayerActions = function(model, makeRetime) {
    var retime = makeRetime(model);
    var same = function(first, second) {
        return !(first.length - second.length) * !first.indexOf(second);
    };

    // EN: Apply key edits within the selected track. Frame one always has a key.
    // RU: Править ключи выбранного слоя. В первом кадре всегда есть ключ.
    var keyEdit = function(mode, scene, track) {
        var frames = track[2].slice();
        var current = model.frame;
        var at = model.exposure(track, current);
        var exact = !(frames[at][0] - current);
        var changed = false;
        if (!mode.indexOf("keyTween") + !mode.indexOf("keyStop") + !mode.indexOf("keyShape")) {
            var bit = !mode.indexOf("keyTween") + 2 * !mode.indexOf("keyStop") + 4 * !mode.indexOf("keyShape");
            var previous = model.keyFlags(frames[at]);
            var value = Math.floor(previous / bit);
            var enabled = value - 2 * Math.floor(value / 2);
            if (exact * (!(bit - 2) + enabled + Math.max(0, frames.length - at - 1))) {
                var key = frames[at].slice();
                key[2] = previous + bit * (1 - 2 * enabled);
                frames[at] = key;
                changed = true;
            } else {
                model.sceneError = "Select a key. Tween also needs a following key.";
            }
        } else {
            if (!mode.indexOf("keyRemove")) {
                if (exact * (current - 1)) {
                    var removed = frames.splice(at, 1);
                    changed = true;
                }
            } else {
                var shapes = model.shapes;
                if (!mode.indexOf("keyBlank")) {
                    shapes = [];
                }
                if (!exact + !mode.indexOf("keyBlank") * model.shapes.length) {
                    var flags = 0;
                    if (exact) {
                        flags = model.keyFlags(frames[at]);
                    } else {
                        if (model.insideTween(frames, at, current)) {
                            flags = model.tweenFlags(frames[at]);
                        }
                    }
                    var added = frames.splice(at + !exact, exact, [current, shapes, flags]);
                    changed = true;
                }
            }
        }
        if (changed) {
            var next = model.replaceLayer(scene, model.layer, [track[0], track[1], frames, track[3]]);
            var applied = model.adoptScene(next, model.layer, current);
        }
    };

    return function(mode, argument, scene) {
        var layers = scene[0];
        var track = layers[model.layer];
        if (!mode.indexOf("seek")) {
            var frame = Math.max(1, Math.min(120, Math.floor(argument)));
            var sought = model.seek(scene, model.layer, frame);
        }
        if (!mode.indexOf("cell")) {
            var layer = Math.floor(argument[0]);
            var frame = Math.max(1, Math.min(120, Math.floor(argument[1])));
            if (layers[layer]) {
                var sought = model.seek(scene, layer, frame);
            }
        }
        if (!mode.indexOf("layerSelect")) {
            if (!Math.max(0, argument - layers.length + 1) * !Math.max(0, 0 - argument)) {
                var sought = model.seek(scene, argument, model.frame);
            }
        }
        if (!mode.indexOf("key") * !track[3]) {
            var key = keyEdit(mode, scene, track);
        }
        if (!mode.indexOf("retimeKey") * !track[3]) {
            var retimed = retime(scene, argument);
        }
        var addingLayer = !mode.indexOf("layerAdd");
        var changingName = addingLayer + !mode.indexOf("layerName");
        if (changingName) {
            var index = 0;
            var valid = !!argument.length * model.validObjectId(argument);
            while (valid * Math.max(0, layers.length - index)) {
                if (addingLayer + !!(index - model.layer)) {
                    valid = !same(layers[index][0], argument);
                }
                index = index + 1;
            }
            if (valid * (addingLayer + !same(track[0], argument))) {
                var next = layers.slice();
                var selected = model.layer;
                if (addingLayer) {
                    selected = next.length;
                    var added = next.push([argument, true, [[1, []]]]);
                } else {
                    next[selected] = [argument, track[1], track[2], track[3]];
                }
                var applied = model.adoptScene(model.sceneArtwork(scene, next, scene[1]), selected, model.frame);
            }
            if (!valid) {
                model.sceneError = "Use an unused layer name.";
            }
        }
        if (mode == "layerVisible" || mode == "layerLock") {
            // EN: A row sends its name, while toolbar and key commands send zero for the active layer.
            // RU: Строка передаёт имя слоя, а панель и клавиши передают ноль для активного слоя.
            var target = model.layer;
            if (argument) {
                target = 0;
                while (target < layers.length && layers[target][0] != argument) {
                    target = target + 1;
                }
            }
            if (layers[target]) {
                var layer = layers[target].slice();
                if (mode == "layerVisible") {
                    layer[1] = !layer[1];
                } else {
                    layer[3] = !layer[3];
                }
                var next = model.replaceLayer(scene, target, layer);
                var applied = model.adoptScene(next, model.layer, model.frame);
            }
        }
        if (!mode.indexOf("layerOrder")) {
            var target = Math.min(layers.length - 1, Math.max(0, model.layer + argument));
            if (target - model.layer) {
                var next = layers.slice();
                next[model.layer] = next[target];
                next[target] = track;
                var applied = model.adoptScene(model.sceneArtwork(scene, next, scene[1]), target, model.frame);
            }
        }
        if (!mode.indexOf("layerRemove") * Math.max(0, layers.length - 1)) {
            var next = layers.slice();
            var removed = next.splice(model.layer, 1);
            var applied = model.adoptScene(model.sceneArtwork(scene, next, scene[1]),
                Math.min(model.layer, next.length - 1), model.frame);
        }
    };
};
