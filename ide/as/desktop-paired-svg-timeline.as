// Copyright (c) 2026 bhgv
// EN: Maintain immutable layer tracks, keyframes and a shared scene library.
// RU: Хранить неизменяемые дорожки слоёв, ключевые кадры и общую библиотеку сцены.


// EN: Add scene accessors to the borrowed worker model. Layer order is back to front.
// RU: Подключить работу со сценой к модели потока. Слои идут от дальнего к переднему.
desktopSVGTimeline = function(model) {
    // EN: Return the current scene, projecting a legacy SVG as one layer at frame one.
    // RU: Вернуть сцену. Обычный SVG соответствует первому кадру одного слоя.
    model.rootScene = function() {
        var scene = model.scene;
        if (!scene) {
            scene = [[["Layer_1", true, [[1, model.shapes]]]], [], [], []];
        }
        return scene;
    };

    // EN: Resolve the timeline shown on the sheet, sharing the document library.
    // RU: Получить таймлайн открытого листа с общей библиотекой документа.
    model.sceneValue = function() {
        var scene = model.rootScene();
        if (model.symbolSlot) {
            var entry = scene[1][model.symbolSlot - 1];
            scene = model.assetScene(entry, scene[1], model.movieTiming(scene)[0]);
        }
        return scene;
    };

    // EN: Find the held exposure at frame in one borrowed layer.
    // RU: Найти экспозицию кадра в заимствованном слое.
    model.exposure = function(layer, frame) {
        var keys = layer[2];
        var index = 0;
        while (Math.max(0, keys.length - index - 1) * !Math.max(0, keys[index + 1][0] - frame)) {
            index = index + 1;
        }
        return index;
    };

    // EN: Resolve the selected layer and retain only the new playhead's exposure.
    // RU: Найти выбранный слой и удержать экспозицию нового положения курсора.
    model.seek = function(scene, layer, frame) {
        var track = scene[0][layer];
        model.frame = frame;
        model.layer = layer;
        model.shapes = model.sample(track, frame, scene[1]);
        var tagged = model.identify(model.shapes);
        model.projected = false;
        model.select([]);
        model.marquee = false;
        model.edit = false;
        model.origin = false;
        model.draft = false;
        model.movingNode = false;
    };

    // EN: Replace one layer in scene without changing any borrowed snapshot.
    // RU: Заменить один слой, сохраняя исходный снимок неизменным.
    model.replaceLayer = function(scene, layer, track) {
        var layers = scene[0].slice();
        layers[layer] = track;
        return model.sceneArtwork(scene, layers, scene[1]);
    };

    // EN: Return a revision replacing the held key's paths in the selected layer.
    // RU: Вернуть ревизию с новыми путями действующего ключа выбранного слоя.
    model.changeExposure = function(scene, layer, frame, shapes) {
        var track = scene[0][layer];
        var keys = track[2].slice();
        var index = model.exposure(track, frame);
        var key = keys[index];
        if (model.insideTween(keys, index, frame)) {
            var inserted = keys.splice(index + 1, 0, [frame, shapes, model.tweenFlags(key)]);
        } else {
            keys[index] = [key[0], shapes, key[2]];
        }
        return model.replaceLayer(scene, layer, [track[0], track[1], keys, track[3]]);
    };

    // EN: Validate a candidate scene before creating an Undo item or moving the cursor.
    // RU: Проверить сцену перед записью Undo и перемещением курсора.
    model.adoptScene = function(scene, layer, frame) {
        var root = model.checkedDocument(scene);
        if (root) {
            var saved = model.remember();
            model.scene = root;
            var sought = model.seek(model.sceneValue(), layer, frame);
        }
        return !!root;
    };

    // EN: Describe layers, keys, scripts, labels and [FPS, minimum frames] for the owner.
    // RU: Передать владельцу слои, ключи, скрипты, метки и [кадров/с, минимум кадров].
    model.timelineView = function() {
        var scene = model.sceneValue();
        var layers = [];
        var library = [];
        var extent = model.movieExtent(scene);
        var at = 0;
        while (Math.max(0, scene[0].length - at)) {
            var track = scene[0][at];
            var keys = [];
            var flags = [];
            var blanks = [];
            var index = 0;
            while (Math.max(0, track[2].length - index)) {
                var key = track[2][index];
                var kept = keys.push(key[0]);
                var marked = flags.push(model.keyFlags(key));
                var empty = blanks.push(!key[1].length);
                index = index + 1;
            }
            var layer = layers.push([track[0], track[1], keys, flags, blanks, !!track[3]]);
            at = at + 1;
        }
        at = 0;
        while (Math.max(0, scene[1].length - at)) {
            var entry = scene[1][at];
            if (entry) {
                var info = entry[4];
                var state = [at + 1, entry[0], entry[1]];
                if (info) {
                    var clip = state.push(info[0], info[1], !!info[2]);
                }
                var logged = library.push(state);
            }
            at = at + 1;
        }
        var action = 0;
        var shape = model.shapes[model.selected];
        if (shape[8]) {
            action = shape[8];
        }
        var view = [model.frame, model.layer, layers, library, extent, model.sceneError, !!model.scene];
        var controls = view.push(model.movieStop(scene, model.frame), action, model.actionFrames(scene),
            scene[3], model.movieTiming(scene), model.symbolSlot);
        var entry = scene[1][model.symbolSlot - 1];
        var parent = 0;
        if (shape[10]) {
            parent = shape[10];
        }
        var scope = view.push(entry[0], !!entry[4], parent);
        return view;
    };
};
