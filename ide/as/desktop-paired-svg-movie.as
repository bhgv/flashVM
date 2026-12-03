// Copyright (c) 2026 bhgv
// EN: Maintain explicit frame stops and frame links on authored artwork.
// RU: Хранить остановки кадров и переходы по нажатию на фигуры.


// EN: Install movie controls on the document worker without executing script.
// RU: Подключить управление роликом к потоку документа без исполнения скриптов.
desktopSVGMovie = function(model) {
    // EN: Read key flags with the zero default used by older scene files.
    // RU: Читать флаги ключа. Для старых сцен значение по умолчанию равно нулю.
    model.keyFlags = function(key) {
        var flags = 0;
        if (key[2]) {
            flags = key[2];
        }
        return flags;
    };

    // EN: Include held exposures through the last key, target, label or action.
    // RU: Учесть экспозиции до последнего ключа, цели, метки или действия.
    model.movieExtent = function(scene) {
        var result = Math.max(1, scene[3].length - 1);
        var layer = 0;
        while (Math.max(0, scene[0].length - layer)) {
            var keys = scene[0][layer][2];
            var at = 0;
            while (Math.max(0, keys.length - at)) {
                var key = keys[at];
                result = Math.max(result, key[0]);
                var item = 0;
                while (Math.max(0, key[1].length - item)) {
                    var target = key[1][item][8];
                    if (target) {
                        result = Math.max(result, target);
                    }
                    item = item + 1;
                }
                at = at + 1;
            }
            layer = layer + 1;
        }
        var actions = model.actionFrames(scene);
        if (actions.length) {
            result = Math.max(result, actions[actions.length - 1]);
        }
        return result;
    };

    // EN: Check whether any visible layer has a stop on this exact frame.
    // RU: Проверить остановку на данном кадре любого видимого слоя.
    model.movieStop = function(scene, frame) {
        var stopped = 0;
        var at = 0;
        while (!stopped * Math.max(0, scene[0].length - at)) {
            var track = scene[0][at];
            var key = track[2][model.exposure(track, frame)];
            stopped = track[1] * !(key[0] - frame) * Math.floor(model.keyFlags(key) / 2);
            at = at + 1;
        }
        return stopped;
    };

    // EN: Resolve a label or frame number to the selected object's numeric target.
    // RU: Найти метку или номер кадра и записать числовую цель выделенного объекта.
    model.linkFrame = function(scene, text, clear) {
        var target = 0;
        var valid = true;
        if (!clear) {
            target = text * 1;
            valid = Math.max(0, target) * !Math.max(0, target - 120) *
                !(target - Math.floor(target)) * !(text.length - ("" + target).length);
            if (!valid) {
                target = model.frameByLabel(scene, text);
                valid = !!target;
            }
        }
        var selected = model.shapes[model.selected];
        if (!!selected * valid) {
            var shape = selected.slice();
            shape[8] = target;
            var shapes = model.shapes.slice();
            var index = model.selected;
            shapes[index] = shape;
            var next = model.changeExposure(scene, model.layer, model.frame, shapes);
            if (model.adoptScene(next, model.layer, model.frame)) {
                model.selected = index;
            }
        } else {
            model.sceneError = "Select an object and enter a frame number or label.";
        }
    };
};
