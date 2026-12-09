// Copyright (c) 2026 bhgv
// EN: Exercise task and frame choice in the paired Dis Watch pane.
// RU: Проверить выбор задачи и кадра в парной панели Watch Dis.

watchTestWorker = ""; // Background resident selected in Tasks / выбранная фоновая задача.
watchTestEditPath = "f0/726f6f74/636f756e74"; // Named root.count / поле root.count.


// EN: Enter a value through the retained Watch editor and submit it with Enter.
// RU: Ввести значение в поле Watch и подтвердить клавишей Enter.
watchTestEditValue = function(value) {
    var selected = _root.handleDesktopDebugConditionKey(1, 65, 1, "", true);
    var entered = _root.handleDesktopDebugConditionKey(4, 0, 0, value, false);
    var submitted = _root.handleDesktopDebugConditionKey(1, 13, 1, "", false);
};


// EN: Start editing through the real Watch row menu on a typed member of the retained record.
// RU: Начать правку через штатное меню строки типизированного поля удерживаемой записи.
watchTestOpenEdit = function(watch, pane) {
    var entry = watch.paths[watchTestEditPath];
    var started = false;
    if (entry) {
        var row = [entry[0], watchTestEditPath, 1];
        var actions = _root.desktopWatchRowActions(watch, row);
        if (actions.join("|").indexOf("Edit value") >= 0) {
            var opened = _root.applyDesktopWatchRowAction(watch, row, "Edit value…", pane.watch);
            var rejected = _root.watchTestEditValue("not a number");
            started = true;
        }
    }
    return started;
};


// EN: Replay two stopped layouts and a saved offset-based card through the real Watch index.
// RU: Передать две раскладки остановки и карточку со смещением штатному индексу Watch.
watchTestMovedLocal = function() {
    var state = [];
    state.disRoot = "f0";
    state.disFrame = "0";
    state.disStop = "1";
    state.stack = [];
    var metadata = "25 1 2f736f757263652e62 696e6974 ";
    var rows = _root.desktopWatchSource(state, metadata + "64:636f756e74\nf0 - word 2b3634 307831", true);
    var indexed = _root.desktopWatchIndex(state, rows);
    var sampled = _root.sampleDesktopWatch(state, false);
    var key = "f0/636f756e74";
    var legacy = "f0/2b3634";
    var scope = state.paths[key][2];
    var pinned = state.pinned.push([legacy, "count", scope]);
    state.formats[scope + "/" + legacy] = "Binary";
    state.disStop = "2";
    var rows = _root.desktopWatchSource(state, metadata + "72:636f756e74\nf0 - word 2b3732 307832", true);
    var indexed = _root.desktopWatchIndex(state, rows);
    var sampled = _root.sampleDesktopWatch(state, false);
    if (state.pinned[0][0] == key && state.paths[key][0][4] == "0x2" &&
        state.changed[key] && state.formats[scope + "/" + key] == "Binary") {
        trace("PASS Dis Watch rebound a saved expression after its local offset moved");
    }
};


// EN: Enter and save a conditional point from the opened source before requesting a pause.
// RU: Ввести и сохранить условную точку в открытом исходнике до запроса паузы.
watchTestBeforePause = function(step, watch, pane, editor) {
    var expression = "count < 0";
    if (step == 1 && pane && editor.frame && editor.path == "/watch_target.b" && !watch.ready &&
        _root.desktopDebugSourceCanBreak(editor)) {
        var opened = _root.openDesktopDebugCondition(editor, 25);
        var entered = _root.handleDesktopDebugConditionKey(4, 0, 0, expression, false);
        var applied = _root.handleDesktopDebugConditionKey(1, 13, 1, "", false);
        watchTestPhase = 11;
    }
    var points = _root.desktopBreakpointLines(editor.path);
    if (step == 11 && points.if25 == expression && points.l25 == 3) {
        var saved = _root.encodeDesktopDebugState(watch);
        if (saved.indexOf("|" + escape(expression) + "\n") >= 0) {
            trace("PASS paired Dis opened source and saved a conditional point before pausing");
            var cleared = _root.changeDesktopDebugSourcePoint(editor, 25, 43, true);
            watchTestPhase = 12;
        }
    }
    if (step == 12 && !points.l25) {
        watchTestPhase = 2;
        var paused = desktopChromeCommands.push([1, 39, ""]);
    }
};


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
                var field = fields[at];
                var decimal = _root.desktopWatchValueText(field, "Decimal");
                var hex = _root.desktopWatchValueText(field, "Hex");
                var binary = _root.desktopWatchValueText(field, "Binary");
                if (decimal == "9007199254740993" && hex == "0x20000000000001" &&
                    binary == "0b100000000000000000000000000000000000000000000000000001") {
                    trace("PASS paired Dis Tasks and Stack selected the worker caller and formatted its 64-bit local");
                    watchTestPhase = 95;
                    var resumed = desktopChromeCommands.push([1, 40, ""]);
                }
            }
            at = at + 1;
        }
    }
};
