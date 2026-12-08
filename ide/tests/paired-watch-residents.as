// Copyright (c) 2026 bhgv
// EN: Exercise task and frame choice in the paired Dis Watch pane.
// RU: Проверить выбор задачи и кадра в парной панели Watch Dis.

watchTestWorker = ""; // Background resident selected in Tasks / выбранная фоновая задача.


// EN: Hit a rendered task or frame row using the pane's current hit geometry.
// RU: Нажать нарисованную строку задачи или кадра по текущей геометрии панели.
watchTestSelect = function(watch, pane, mode, wanted) {
    watch.mode = mode;
    watch.top = 0;
    var painted = _root.paintDesktopWatch();
    var index = 0;
    var found = false;
    while (index < watch.rows.length && !found) {
        var row = watch.rows[index];
        if ((mode == 3 && row[0] == wanted) || (mode == 4 && row.frame == wanted)) {
            var canvas = pane.watch;
            var point = [];
            point.x = 24;
            point.y = canvas.rows._y + index * 18 + 8;
            var mapped = canvas.localToGlobal(point);
            var clicked = _root.desktopWatchClick(watch, pane, point.x, point.y);
            found = true;
        }
        index = index + 1;
    }
    return found;
};


// EN: Select and stop a second resident, then choose its caller in the actual Stack pane.
// RU: Выбрать и остановить вторую задачу, затем выбрать вызывающий кадр в панели Stack.
watchTestResidents = function(step, watch, pane) {
    if (step == 91 && desktopDisTasks && desktopDebugTaskRows.length == 2) {
        var first = desktopDebugTaskRows[0][0];
        var second = desktopDebugTaskRows[1][0];
        watchTestWorker = first;
        if (watchTestWorker == watch.taskId) {
            watchTestWorker = second;
        }
        if (_root.watchTestSelect(watch, pane, 3, watchTestWorker)) {
            watchTestPhase = 92;
        }
    }
    if (step == 92 && watch.taskId == watchTestWorker && !watch.ready) {
        var paused = desktopChromeCommands.push([1, 39, ""]);
        watchTestPhase = 93;
    }
    if (step == 93 && watch.ready && watch.stack.length >= 2 && _root.watchTestSelect(watch, pane, 4, "1")) {
        watchTestPhase = 94;
    }
    if (step == 94 && watch.ready && watch.disFrame == "1" && watch.functionName == "worker") {
        var fields = watch.parents.f1;
        var at = 0;
        while (at < fields.length && watchTestPhase == 94) {
            if (fields[at][6] == "sentinel") {
                trace("PASS paired Dis Tasks and Stack selected the worker caller and its locals");
                watchTestPhase = 95;
                var resumed = desktopChromeCommands.push([1, 40, ""]);
            }
            at = at + 1;
        }
    }
};
