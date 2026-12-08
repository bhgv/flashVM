// Copyright (c) 2026 bhgv
// EN: Collect the stopped target's ordinary Watch rows.
// RU: Собрать обычные строки Watch остановленной цели.
desktopWatchValueRows = function(canvas, list, watch, wide, height) {
    list._y = _root.desktopWatchSourceControls(canvas, watch, wide);
    var rows = [];
    watch.visits = 0;
    if (!(watch.mode - 2)) {
        var pins = _root.desktopPinnedWatchRows(watch, rows);
    } else {
        if (!(watch.mode - 1) * !!watch.focus) {
            var links = _root.desktopWatchLinks(watch, rows);
            if (Math.max(0, height - 155) * Math.max(0, wide - 212)) {
                var graph = _root.desktopWatchGraph(canvas, watch, wide, list._y);
                list._y = list._y + 78;
            }
        } else {
            var at = 0;
            while (Math.max(0, watch.frames.length - at)) {
                var frame = watch.frames[at];
                if (!watch.mode) {
                    var item = rows.push([[frame, "-", "", "Frame " + frame.substr(1), "", ""],
                        frame, 0, true, !watch.open[frame], false]);
                }
                if (!watch.open[frame] + !!watch.mode) {
                    var fields = _root.desktopWatchChildren(watch, rows, frame, frame, "|", !watch.mode);
                }
                at = at + 1;
            }
        }
    }
    return rows;
};
