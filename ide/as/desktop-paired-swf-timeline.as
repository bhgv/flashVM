// Copyright (c) 2026 bhgv
// EN: Plan display-list changes and frame actions in exposure order.
// RU: Составлять изменения списка показа и действия в порядке экспозиций.


// EN: Emit logical commands through the scope's writer. Resolve characters
// through the shared dictionary and compare placements between adjacent frames.
// RU: Записать команды через запись области. Брать ресурсы из общего
// словаря и сравнивать размещения соседних кадров.
desktopSWFTimeline = function(model, scene, records, actions, place, emit, good, hex) {
    var placed = records[0];
    var frames = model.movieExtent(scene);
    var previous = [];
    var frame = 1;
    while (good() * !Math.max(0, frame - frames)) {
        var shapes = model.scenePaths(scene, frame);
        var display = [];
        var depth = 1;
        var limit = Math.max(shapes.length, previous.length);
        while (good() * !Math.max(0, depth - limit)) {
            var at = depth - 1;
            var before = previous[at];
            var after = false;
            if (shapes[at]) {
                after = place(shapes[at]);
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
            depth = depth + 1;
        }
        previous = display;
        var label = scene[3][frame];
        if (label) {
            var named = emit("L " + label);
        }
        if (model.movieStop(scene, frame)) {
            var stopped = emit("A 0700");
        }
        if (actions[frame]) {
            var action = emit("A " + hex(actions[frame]));
        }
        var written = emit("F");
        frame = frame + 1;
    }
    var closed = emit("E");
};
