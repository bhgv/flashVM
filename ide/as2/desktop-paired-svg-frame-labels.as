// Copyright (c) 2026 bhgv
// EN: Maintain unique timeline labels alongside artwork and frame scripts.
// RU: Хранить уникальные метки таймлайна рядом с графикой и скриптами кадров.


// EN: Install label operations on the worker model. Labels use frame indices;
// empty slots hold no label and the highest occupied slot sets their extent.
// RU: Подключить операции с метками к модели потока. Метки индексируются
// номером кадра, а последний занятый элемент определяет протяжённость.
desktopSVGFrameLabels = function(model) {
    // EN: Find a nonempty exact label in a borrowed revision, or return zero.
    // RU: Найти непустую точную метку в заимствованной ревизии или вернуть ноль.
    model.frameByLabel = function(scene, name) {
        var labels = scene[3];
        var found = 0;
        var frame = 1;
        while (!found * !!name * Math.max(0, labels.length - frame)) {
            var label = labels[frame];
            found = frame * !(label.length - name.length) * !label.indexOf(name);
            frame = frame + 1;
        }
        return found;
    };

    // EN: Budget the exact name and up to seven record delimiters and digits.
    // RU: Учесть имя и до семи знаков номера и разделителей записи.
    model.frameLabelCost = function(scene) {
        var labels = scene[3];
        var cost = 0;
        var frame = 1;
        while (Math.max(0, labels.length - frame)) {
            var length = labels[frame].length;
            cost = cost + length + 7 * !!length;
            frame = frame + 1;
        }
        return cost;
    };

    // EN: Set or clear the specified frame's label as one Undo item. Return a
    // field diagnostic on refusal. A copied label array leaves older revisions live.
    // RU: Задать или удалить метку кадра одной правкой Undo. При отказе вернуть
    // сообщение поля. Копия массива меток сохраняет прежние ревизии.
    model.putFrameLabel = function(scene, frame, name) {
        var labels = scene[3];
        var previous = "";
        if (labels[frame]) {
            previous = labels[frame];
        }
        var owner = model.frameByLabel(scene, name);
        var error = "";
        var valid = Math.max(0, frame) * !Math.max(0, frame - 120) * !(frame - Math.floor(frame));
        if (!valid + !model.validObjectId(name)) {
            error = "Up to 64 characters. Start with a letter or _.";
        } else {
            if (owner * (frame - owner)) {
                error = "This label belongs to frame " + owner + ".";
            } else {
                if (Math.abs(previous.length - name.length) + !!previous.indexOf(name)) {
                    var next = labels.slice();
                    while (Math.max(0, frame - next.length)) {
                        var padded = next.push("");
                    }
                    next[frame] = name;
                    while (next.length * !next[next.length - 1]) {
                        var trimmed = next.pop();
                    }
                    var selected = model.selected;
                    var updated = scene.slice();
                    updated[3] = next;
                    if (model.adoptScene(updated, model.layer, model.frame)) {
                        model.selected = selected;
                    } else {
                        error = model.sceneError;
                    }
                }
            }
        }
        return error;
    };
};
