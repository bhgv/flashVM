// Copyright (c) 2026 bhgv
// EN: Emit display-list deltas and frame actions for any SWF timeline.
// RU: Записывать изменения списка показа и действия любого таймлайна SWF.


// EN: Emit all frames in order through the scope's tag writer.
// RU: Записать кадры по порядку через функцию тегов данной области.
desktopSWFTimeline = function(model, scene, codec, records, actions, place, emit, good) {
    var scalar = codec[0];
    var placed = records[0];
    var writeName = records[3];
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
                var removed = [];
                var written = scalar(removed, depth, 2);
                var written = emit(28, removed);
            }
            if (after) {
                if (retain) {
                    if (!!before[3].indexOf(after[3]) + Math.abs(before[3].length - after[3].length)) {
                        var written = emit(26, placed(0, depth, after[1], ""));
                    }
                } else {
                    var written = emit(26, placed(after[0], depth, after[1], after[2]));
                }
            }
            depth = depth + 1;
        }
        previous = display;
        var label = scene[3][frame];
        if (label) {
            var bytes = [];
            var encoded = writeName(bytes, label);
            var written = emit(43, bytes);
        }
        if (model.movieStop(scene, frame)) {
            var written = emit(12, [7, 0]);
        }
        if (actions[frame]) {
            var written = emit(12, actions[frame]);
        }
        var written = emit(1, []);
        frame = frame + 1;
    }
    var written = emit(0, []);
    return frames;
};
