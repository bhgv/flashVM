// Copyright (c) 2026 bhgv
// EN: Maintain scene timing, explicit frame stops and links on authored artwork.
// RU: Хранить темп сцены, остановки кадров и переходы по нажатию на фигуры.


// EN: Install movie controls on the document worker without executing script.
// RU: Подключить управление роликом к потоку документа без исполнения скриптов.
desktopSVGMovie = function(model) {
    // EN: Borrow [frames per second, minimum frames] from a scene. Older
    // documents play at 12 FPS with their authored extent.
    // RU: Получить [кадров в секунду, минимум кадров] из сцены. Старые
    // документы проигрывают авторскую длину с частотой 12 кадров/с.
    model.movieTiming = function(scene) {
        var timing = scene[4];
        if (!timing) {
            timing = [12, 0];
        }
        return timing;
    };


    // EN: Set field 0 (FPS) or 1 (minimum frames) from the owner's text.
    // Apply one scene revision or return a diagnostic for the input field.
    // RU: Задать поле 0 (кадров/с) или 1 (минимум кадров) по введённой строке.
    // Применить одну ревизию сцены либо вернуть сообщение для поля ввода.
    model.putMovieTiming = function(scene, field, text) {
        var speed = !field;
        var number = text * 1;
        var spelling = "" + number;
        var minimum = 1 * speed;
        var maximum = 60 * speed + 120 * !speed;
        var valid = (speed + !(field - 1)) * Math.max(0, number - minimum + 1) *
            !Math.max(0, number - maximum) * !(number - Math.floor(number)) *
            !!text.length * !(text.length - spelling.length) * !text.indexOf(spelling);
        var error = "";
        if (speed * model.symbolSlot) {
            valid = false;
        }
        if (valid) {
            var timing = model.movieTiming(scene);
            if (number - timing[field]) {
                var next = scene.slice();
                next[4] = timing.slice();
                next[4][field] = number;
                var selected = model.selected;
                var node = model.node;
                if (model.adoptScene(next, model.layer, model.frame)) {
                    model.selected = selected;
                    model.node = node;
                } else {
                    error = model.sceneError;
                }
            }
        } else {
            error = "Enter 0 to 120 frames.";
            if (speed) {
                error = "Enter 1 to 60 FPS.";
                if (model.symbolSlot) {
                    error = "MovieClips use the stage frame rate.";
                }
            }
        }
        return error;
    };


    // EN: Read key flags with the zero default used by older scene files.
    // RU: Читать флаги ключа. Для старых сцен значение по умолчанию равно нулю.
    model.keyFlags = function(key) {
        var flags = 0;
        if (key[2]) {
            flags = key[2];
        }
        return flags;
    };

    // EN: Include the user's minimum and all keys, button targets, labels and actions.
    // RU: Учесть заданный минимум, все ключи, цели кнопок, метки и скрипты.
    model.movieExtent = function(scene) {
        var result = Math.max(1, scene[3].length - 1);
        result = Math.max(result, model.movieTiming(scene)[1]);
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
                    if (target * !key[1][item][10]) {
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
            var flags = Math.floor(model.keyFlags(key) / 2);
            stopped = track[1] * !(key[0] - frame) * (flags - 2 * Math.floor(flags / 2));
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
        if (!!selected * valid * !model.locked() * (!model.symbolSlot + !!scene[1][model.symbolSlot - 1][4])) {
            var shape = selected.slice();
            shape[8] = target;
            shape[10] = 0;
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
