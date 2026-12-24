// Copyright (c) 2026 bhgv
// EN: Drive the paired debugger against a real held DisVM frame and sample RPC.
// RU: Проверить парный отладчик на живом кадре DisVM и снять показатели RPC.

watchTestTerminal = _root.onTerminalEvent; // Original terminal credit handler / штатная обработка кредитов.
watchTestPhase = 0; // Ordered attach, pause, diagnostics and resume / порядок действий.
watchTestBuffer = ""; // Copied opened source revision / копия открытого исходника.
watchTestPrinted = false; // One stopped snapshot in failure output / одна запись об остановке.


// EN: Verify the opened record branch and the selected cycle's adjacency view.
// RU: Проверить раскрытую ветку и список связей выбранного цикла.
watchTestCycle = function(watch, pane) {
    var edges = watch.parents.f0;
    var at = 0;
    var link = false;
    while (at < edges.length) {
        var field = edges[at];
        if (field[2].indexOf("record") == 0 && field[6] == "root") {
            link = field;
        }
        at = at + 1;
    }
    var valid = false;
    if (link && pane.watch) {
        watch.open["f0/" + link[5]] = true;
        watch.focus = link[1];
        var tree = _root.paintDesktopWatch();
        var rows = watch.rows;
        var cycle = false;
        var at = 0;
        while (at < rows.length) {
            cycle = cycle || rows[at][5];
            at = at + 1;
        }
        watch.mode = 1;
        var shown = _root.paintDesktopWatch();
        valid = !!(cycle && watch.rows.length && watch.path);
    }
    return valid;
};


// EN: Hit one real Watch button in global hit-test coordinates.
// RU: Нажать настоящую кнопку Watch в глобальных координатах hit-test.
watchTestButton = function(watch, pane, button) {
    var canvas = pane.watch;
    var width = canvas._hitWidth;
    var x = width * (2 * button - 1) / 6;
    var point = [];
    point.x = x;
    point.y = 30;
    var mapped = canvas.localToGlobal(point);
    var clicked = _root.desktopWatchClick(watch, pane, point.x, point.y);
};


// EN: Check both diagnostics in the committed pane, regardless of descriptor batching.
// RU: Проверить обе секции в опубликованном окне при любой упаковке дескрипторов.
watchTestTransportVisible = function() {
    var slot = 1;
    var visible = false;
    while (slot <= 8 && !visible) {
        var pane = _root.desktopRootWindow(slot);
        if (pane && pane._visible && pane.caption.text == "Debug: StyxRPC") {
            var body = pane.body.text;
            visible = body.indexOf("C SDK transport\nTurns ") >= 0 &&
                body.indexOf("Peer named registry\nNames ") >= 0;
        }
        slot = slot + 1;
    }
    return visible;
};


// EN: Toggle a Limbo breakpoint via its actual source tab and wait for both marker replies.
// RU: Переключить точку Limbo через вкладку исходника и дождаться обеих меток.
watchTestGutter = function(step, watch, caret, use) {
    if (step == 6 && caret == use && use >= 0) {
        var tab = watch.sourceGroup.active;
        if (tab && tab.task && _root.changeDesktopDebugSourcePoint(tab, 25, 43, true)) {
            watchTestPhase = 61;
        }
    }
    var points = _root.desktopBreakpointLines(watch.path);
    if (step == 61 && points.l25) {
        var cleared = _root.changeDesktopDebugSourcePoint(watch.sourceGroup.active, 25, 43, true);
        watchTestPhase = 62;
    }
    if (step == 62 && !points.l25) {
        trace("PASS paired Limbo source gutter set and cleared a confirmed point");
        watchTestPhase = 7;
        var closed = _root.hideDesktopDebugTabs(watch.sourceGroup, true);
    }
};


// EN: Send the same toolbar actions as the paired menu, using committed tickets.
// RU: Передать действия парного меню с билетами опубликованной сцены.
onTerminalEvent = function() {
    var delay = _root.watchTestTerminal();
    if (desktopReady && !desktopOutgoing && !desktopOpen && !desktopSceneEnded) {
        var step = watchTestPhase;
        var watch = desktopWatch;
        var pane = _root.desktopRootWindow(watch.slot);
        var editor = watch.sourceGroup.active;
        if (!step) {
            watchTestPhase = 1;
            var tracked = _root.trackDesktopAttachedMovie(38);
            var attached = desktopChromeCommands.push([1, 38, ""]);
        }
        var catalog = _root.watchTestBeforePause(step, watch, pane, editor);
        if (step == 2 && watch.ready) {
            if (!watchTestPrinted) {
                watchTestPrinted = true;
                var report = trace("Watch snapshot: " + watch.path + " line " + watch.line + " " + watch.functionName +
                    " root slots " + watch.parents.f0.join("|"));
            }
            if (_root.watchTestCycle(watch, pane) && _root.watchTestOpenEdit(watch, pane)) {
                var moved = _root.watchTestMovedLocal();
                watchTestPhase = 21;
            }
        }
        var edit = desktopDebugCondition;
        if (step == 21 && edit.valueWatch == watch && !edit.pending && edit.problem) {
            watchTestPhase = 22;
            var accepted = _root.watchTestEditValue("999");
        }
        if (step == 22 && watch.ready && !edit && watch.changed[watchTestEditPath] &&
            watch.paths[watchTestEditPath][0][4] == "0x3e7") {
            trace("PASS paired Dis Watch refused invalid input and applied a nested scalar at the same stop");
            watch.symbol = "root";
            var labeled = _root.paintDesktopWatch();
            watchTestPhase = 3;
            var report = trace("Watch source requested");
            var opened = _root.watchTestButton(watch, pane, 1);
        }
        if (step == 3 && editor.frame && editor.path == watch.path && !desktopWatchNavigation) {
            watchTestPhase = 4;
            var report = trace("Watch opened " + editor.path);
            var read = _root.queueDesktopEditorJob(editor, ["snapshot", 65536], function(reply) {
                watchTestBuffer = reply[2];
            }, false);
        }
        var declaration = watchTestBuffer.indexOf("root :=");
        var use = watchTestBuffer.indexOf("root.child");
        var caret = editor.frame[5][4];
        if (step == 4 && caret > 0 && declaration >= 0) {
            var line = watchTestBuffer.substr(0, caret).split("\n").length;
            if (line == watch.line) {
                watchTestPhase = 5;
                var report = trace("Watch definition requested");
                var definition = _root.watchTestButton(watch, pane, 2);
            }
        }
        if (step == 5 && caret == declaration && declaration >= 0) {
            watchTestPhase = 6;
            var report = trace("Watch next use requested from " + caret + " to " + use);
            var occurrence = _root.watchTestButton(watch, pane, 3);
        }
        var gutter = _root.watchTestGutter(step, watch, caret, use);
        if (step == 7 && !watch.sourceGroup.active) {
            watchTestPhase = 8;
            var inspected = desktopChromeCommands.push([1, 51, ""]);
        }
        if (step == 8 && _root.watchTestTransportVisible()) {
            trace("PASS paired StyxRPC pane published both sets of counters");
            watchTestPhase = 9;
            var resumed = desktopChromeCommands.push([1, 40, ""]);
        }
        if (step == 9 && !watch.ready && !watch.sourceGroup.stopped && pane) {
            var logged = trace("PASS paired Watch displayed named slots, opened source, navigated uses and cleared on resume");
            watchTestPhase = 91;
        }
        var checked = _root.watchTestResidents(step, watch, pane);
        if (step == 95 && !watch.ready && pane) {
            watchTestPhase = 10;
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
    if (delay < 0) {
        delay = 25;
    }
    return delay;
};
