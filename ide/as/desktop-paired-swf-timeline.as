// Copyright (c) 2026 bhgv
// EN: Plan display-list changes and frame actions in exposure order.
// RU: Составлять изменения списка показа и действия в порядке экспозиций.


// EN: Mark visible keys and the in-between frames of their tween spans. The
// frozen placements at every other frame are inherited from the preceding one.
// RU: Отметить видимые ключи и промежуточные кадры их интерполяции.
// На остальных кадрах размещения наследуются от предыдущего кадра.
desktopSWFExposureChanges = function(model, scene) {
    var changed = [];
    changed[1] = true;
    var layers = scene[0];
    var layer = 0;
    while (Math.max(0, layers.length - layer)) {
        var track = layers[layer];
        if (track[1]) {
            var keys = track[2];
            var at = 0;
            while (Math.max(0, keys.length - at)) {
                var key = keys[at];
                var frame = key[0];
                changed[frame] = true;
                if (model.tweenFlags(key) * Math.max(0, keys.length - at - 1)) {
                    var end = keys[at + 1][0];
                    frame = frame + 1;
                    while (Math.max(0, end - frame)) {
                        changed[frame] = true;
                        frame = frame + 1;
                    }
                }
                at = at + 1;
            }
        }
        layer = layer + 1;
    }
    return changed;
};


// EN: Emit commands for the given extent and compiled actions. Resolve each
// shape through place, send matrices and other records through the two writers.
// RU: Записать команды на заданную длину с готовыми действиями кадров.
// Получать размещения через place, передавать матрицы и прочие команды двум писателям.
desktopSWFTimeline = function(model, scene, frames, actions, place, writers, good, changes) {
    var put = writers[0];
    var emit = writers[1];
    var previous = [];
    var previousPaths = [];
    var frame = 1;
    var changed = changes(model, scene);
    while (good() * !Math.max(0, frame - frames)) {
        var stopped = false;
        if (changed[frame]) {
            var shapes = model.scenePaths(scene, frame);
            var display = [];
            var depth = 1;
            var limit = Math.max(shapes.length, previous.length);
            while (good() * !Math.max(0, depth - limit)) {
                var at = depth - 1;
                var before = previous[at];
                var shape = shapes[at];

                // EN: A nonzero identity belongs to immutable authored artwork.
                // RU: Ненулевой ID принадлежит неизменной авторской фигуре.
                var held = !!before * !!shape[5] * !(previousPaths[at][5] - shape[5]);
                if (held) {
                    display[at] = before;
                } else {
                    var after = false;
                    if (shape) {
                        after = place(shape);
                        display[at] = after;
                    }
                    var retain = false;
                    if (!!before * !!after) {
                        retain = !(before[0] - after[0]) * !(before[2].length - after[2].length) *
                            !before[2].indexOf(after[2]);
                    }
                    if (!!before * !retain) {
                        var removed = emit("D " + depth);
                    }
                    if (after) {
                        if (retain) {
                            if (!!before[3].indexOf(after[3]) + Math.abs(before[3].length - after[3].length)) {
                                var moved = put(0, depth, after[1], "");
                            }
                        } else {
                            var inserted = put(after[0], depth, after[1], after[2]);
                        }
                    }
                }
                depth = depth + 1;
            }
            previous = display;
            previousPaths = shapes;
            stopped = model.movieStop(scene, frame);
        }
        var label = scene[3][frame];
        if (label) {
            var named = emit("L " + label);
        }
        if (stopped) {
            var written = emit("A 0700");
        }
        if (actions[frame]) {
            var action = emit("A " + actions[frame]);
        }
        var written = emit("F");
        frame = frame + 1;
    }
    var closed = emit("E");
};


// EN: Sample one frozen clip once. Keep adjacent verbatim records together and
// retain placement matrices in document coordinates for any registration point.
// RU: Один раз просчитать снимок клипа. Хранить смежные неизменяемые записи
// вместе, а матрицы размещения — в координатах документа для любой регистрации.
desktopSWFClipPlan = function(model, scope, frames, actions, place, timeline, good, changes) {
    var commands = [];
    var text = [];


    // EN: Save intervening frame, action, label and removal records as one chunk.
    // RU: Сохранить последовательность кадров, действий, меток и удалений одним блоком.
    var flush = function() {
        if (text.length) {
            var added = commands.push([text.join("\n")]);
            text = [];
        }
    };


    // EN: Borrow the immutable matrix of the next placement without adjusting it.
    // RU: Заимствовать неизменную матрицу очередного размещения без смещения.
    var put = function(id, depth, matrix, name) {
        var saved = flush();
        var added = commands.push([false, id, depth, matrix, name]);
    };


    // EN: Accumulate a literal command common to all registration points.
    // RU: Добавить готовую команду, общую для всех точек регистрации.
    var emit = function(record) {
        var added = text.push(record);
    };

    var recorded = timeline(model, scope, frames, actions, place, [put, emit], good, changes);
    var saved = flush();
    return commands;
};
