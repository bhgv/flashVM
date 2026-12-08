// Copyright (c) 2026 bhgv
// EN: Collect the stopped target's ordinary Watch rows.
// RU: Собрать обычные строки Watch остановленной цели.
desktopWatchValueRows = function(canvas, list, watch, wide, height) {
    list._y = _root.desktopWatchSourceControls(canvas, watch, wide);
    if (watch.ready && watch.mode != 1) {
        list._y = list._y + _root.paintDesktopWatchSearch(watch, canvas, wide, list._y, height - list._y - 50);
    }
    var rows = [];
    watch.visits = 0;
    if (watch.mode == 2) {
        var pins = _root.desktopPinnedWatchRows(watch, rows);
    } else {
        if (watch.mode == 1 && watch.focus) {
            var links = _root.desktopWatchLinks(watch, rows);
            if (height > 155 && wide > 212) {
                var graph = _root.desktopWatchGraph(canvas, watch, wide, list._y);
                list._y = list._y + 78;
            }
        } else {
            var at = 0;
            while (at < watch.frames.length) {
                var frame = watch.frames[at];
                if (!watch.mode) {
                    var item = rows.push([[frame, "-", "", "Frame " + frame.substr(1), "", ""],
                        frame, 0, true, !watch.open[frame], false]);
                }
                if (!watch.open[frame] || watch.mode) {
                    var fields = _root.desktopWatchChildren(watch, rows, frame, frame, "|", !watch.mode);
                }
                at = at + 1;
            }
        }
    }
    return rows;
};
