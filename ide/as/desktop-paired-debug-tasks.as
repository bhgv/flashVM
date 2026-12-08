// Copyright (c) 2026 bhgv
// EN: Present copied FlashVM worker states and forward selection through the desktop.
// RU: Показывать копии состояний задач FlashVM и передавать выбор через рабочий стол.

desktopDebugTask = "";
desktopDebugTaskRows = [];


// EN: Replace the list from one acknowledged debugger endpoint snapshot.
// RU: Заменить список одним подтверждённым снимком отладчика.
recvDesktopDebugTasks = function(text) {
    var lines = text.split("\n");
    var selected = lines[0];
    var found = false;
    var rows = [];
    var states = "rps";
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
    desktopDebugTask = selected;
    desktopDebugTaskRows = rows;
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
        if (id == "0") {
            status = "paused";
        }
    }
    if (state == "g") {
        status = "finished";
    }
    var cell = list.createEmptyMovieClip("task" + index, index + 1);
    cell._y = index * 18;
    cell._hitWidth = width;
    cell._hitHeight = 18;
    var background = 14673141;
    if (id == desktopDebugTask) {
        background = 13737676;
    }
    var fill = _root.paintDesktopSVGRect(cell, 0, 0, width, 17, background);
    var caption = _root.desktopCodeText(cell, "name", 1, 5, 0, width - 10, 17, 2107702);
    caption.text = label + "  " + status;
};


// EN: Submit an exact server ID and wait for confirmation before marking it selected.
// RU: Передать точный ID сервера и дождаться подтверждения для подсветки выбора.
clickDesktopDebugTask = function(row) {
    if (row[1] != "g") {
        var selected = desktopChromeCommands.push([1, 52, row[0]]);
    }
};
