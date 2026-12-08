// Copyright (c) 2026 bhgv
// EN: Plan display-list changes and frame actions in exposure order.
// RU: Составлять изменения списка показа и действия в порядке экспозиций.


// EN: Emit logical commands through the scope's writer. Resolve characters
// through the shared dictionary and compare placements between adjacent frames.
// RU: Записать команды через запись области. Брать ресурсы из общего
// словаря и сравнивать размещения соседних кадров.
desktopSWFTimeline = function(model, scene, records, actions, place, emit, good) {
    var placed = records[0];
    var frames = model.movieExtent(scene);
    var previous = [];
    var previousPaths = [];
    var frame = 1;
    while (good() * !Math.max(0, frame - frames)) {
        var shapes = model.scenePaths(scene, frame);
        var display = [];
        var depth = 1;
        var limit = Math.max(shapes.length, previous.length);
        while (good() * !Math.max(0, depth - limit)) {
            var at = depth - 1;
            var before = previous[at];
            var shape = shapes[at];

            // EN: A nonzero identity belongs to immutable authored artwork
            // in this snapshot. Tween samples have identity zero.
            // RU: Ненулевой ID принадлежит неизменной фигуре снимка.
            // У промежуточного кадра ID равен нулю.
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
                            var moved = emit(placed(0, depth, after[1], ""));
                        }
                    } else {
                        var inserted = emit(placed(after[0], depth, after[1], after[2]));
                    }
                }
            }
            depth = depth + 1;
        }
        previous = display;
        previousPaths = shapes;
        var label = scene[3][frame];
        if (label) {
            var named = emit("L " + label);
        }
        if (model.movieStop(scene, frame)) {
            var stopped = emit("A 0700");
        }
        if (actions[frame]) {
            var action = emit("A " + actions[frame]);
        }
        var written = emit("F");
        frame = frame + 1;
    }
    var closed = emit("E");
};
