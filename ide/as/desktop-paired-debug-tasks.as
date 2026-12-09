// Copyright (c) 2026 bhgv
// EN: Present copied FlashVM and DisVM task states and forward selection through the desktop.
// RU: Показывать копии состояний задач FlashVM и DisVM и передавать выбор через рабочий стол.

desktopDebugTask = "";
desktopDebugTaskRows = [];
desktopDisTasks = false; // Dis supervisor is the current task source / источник задач Dis.
desktopDisTasksPartial = false; // List omitted some live residents / неполный список задач.


// EN: Decode the shared task list and mark a retired selection.
// RU: Декодировать общий список задач и отметить завершившийся выбранный поток.
desktopDebugTaskList = function(text) {
    var lines = text.split("\n");
    var selected = lines[0];
    var found = false;
    var rows = [];
    var states = "rpst";
    var at = 1;
    while (at < lines.length) {
        var row = lines[at].split(" ");
        if (row.length == 2 && row[0].length &&
            row[1].length == 1 && states.indexOf(row[1]) >= 0) {
            var stored = rows.push(row);
            found = found || row[0] == selected;
        }
        at = at + 1;
    }
    if (selected && !found) {
        var retired = rows.push([selected, "g"]);
    }
    return [selected, rows];
};


// EN: Switch observation history when changing threads, keeping pins as expressions.
// RU: При смене потока переключить историю наблюдения, сохранив выражения Watch.
selectDesktopWatchSample = function(watch, selected, rows) {
    if (watch.taskId != selected) {
        var histories = [];
        var at = 0;
        while (at < rows.length) {
            var id = rows[at][0];
            histories["t" + id] = watch.histories["t" + id];
            at = at + 1;
        }
        histories["t" + watch.taskId] = watch.history;
        watch.histories = histories;
        watch.history = histories["t" + selected] || [];
        watch.taskId = selected;
        watch.sampled = false;
        watch.paths = [];
        watch.pathOrder = [];
        watch.parents = [];
        watch.incoming = [];
        watch.changed = [];
        watch.stack = [];
        watch.disStop = "";
        watch.disRoot = "";
        watch.frames = [];
        watch.ready = false;
        var cleared = _root.beginDesktopWatchPages(watch, "");
        watch.top = 0;
        watch.menu = false;
    }
};


// EN: Follow a newly stopped worker only while the selected task is running.
// RU: Перейти к новой остановке потока, если выбранный поток ещё исполняется.
desktopDebugNewStop = function(before, selected, rows) {
    var stopped = [];
    var at = 0;
    while (at < before.length) {
        var row = before[at];
        stopped["t" + row[0]] = row[1] == "s";
        at = at + 1;
    }
    var follow = false;
    var busy = false;
    var at = 0;
    while (at < rows.length) {
        var row = rows[at];
        if (row[0] == selected) {
            busy = row[1] == "s" || row[1] == "p" || row[1] == "t";
        } else {
            if (!follow && row[1] == "s" && row[0] != "0" && !stopped["t" + row[0]]) {
                follow = row;
            }
        }
        at = at + 1;
    }
    return !busy && follow;
};


// EN: Publish the acknowledged target before applying its Watch snapshot.
// RU: Показать выбранный поток перед приёмом его снимка Watch.
recvDesktopDebugTasks = function(text, flags) {
    desktopDisTasks = !!(flags & 1);
    desktopDisTasksPartial = !!(flags & 2);
    var tasks = _root.desktopDebugTaskList(text);
    var follow = _root.desktopDebugNewStop(desktopDebugTaskRows, tasks[0], tasks[1]);
    if (follow && tasks[0] == desktopDebugTask) {
        var focused = _root.clickDesktopDebugTask(desktopWatch, follow);
    }
    desktopDebugTask = tasks[0];
    desktopDebugTaskRows = tasks[1];
    var display = _root.followDesktopDisDisplay();
    if (desktopWatch) {
        var selected = _root.selectDesktopWatchSample(desktopWatch, tasks[0], tasks[1]);
    }
    if (_root.paintDesktopWatch()) {
        var presented = _root.presentDesktopEditor(_root.desktopRootWindow(desktopWatch.slot), true);
    }
};


// EN: Render an immutable task row with the matching hit geometry.
// RU: Нарисовать копию строки задачи с соответствующей геометрией попадания.
paintDesktopDebugTask = function(list, row, index, width) {
    var id = row[0];
    var state = row[1];
    var label = "Task " + id;
    if (id == "0") {
        label = "Timeline";
    }
    var status = "running";
    if (state == "s") {
        status = "stopped";
    }
    if (state == "p") {
        status = "pause pending";
    }
    if (state == "t") {
        status = "stepping";
    }
    if (state == "g") {
        status = "finished";
    }
    var cell = list.createEmptyMovieClip("task" + index, index + 1);
    cell._y = index * 18;
    cell._hitWidth = width;
    cell._hitHeight = 18;
    var background = 14673141;
    if (id == list.selectedTask) {
        background = 13737676;
    }
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 17, background);
    var caption = _root.desktopCodeText(cell, "name", 1, 5, 0, width - 10, 17, 2107702);
    caption.text = label + "  " + status;
};


// EN: Submit an exact server ID and wait for confirmation before marking it selected.
// RU: Передать точный ID сервера и дождаться подтверждения для подсветки выбора.
clickDesktopDebugTask = function(watch, row) {
    if (row[1] != "g") {
        var editor = watch.localEditor;
        if (editor) {
            if (editor.sceneMovie.selectTask(row[0] * 1)) {
                var awake = _root.wakeDesktopSVGDebug(editor);
            }
        } else {
            var selected = desktopChromeCommands.push([1, 52, row[0]]);
        }
    }
};


// EN: Control the timeline and current workers without changing the stack selection.
// RU: Управлять шкалой и текущими потоками без смены выбранного стека.
controlDesktopDebugTasks = function(watch, pause) {
    var editor = watch.localEditor;
    if (editor) {
        if (!pause && editor.movieDebugDirty) {
            var rebuilt = _root.restartDesktopEditedMovie(editor);
        } else {
            var command = 10;
            if (pause) {
                command = 9;
            }
            if (editor.sceneMovie.control(command)) {
                editor.movieLeavingStop = editor.sceneMovie.debugStop;
                var awake = _root.wakeDesktopSVGDebug(editor);
            }
        }
    } else {
        var action = 56;
        if (pause) {
            action = 55;
        }
        var sent = desktopChromeCommands.push([1, action, ""]);
    }
};
