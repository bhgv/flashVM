// Copyright (c) 2026 bhgv
// EN: Drive an unnamed Limbo document through the local debugger's Apply workflow.
// RU: Проверить цикл Apply в локальном отладчике на неназванном Limbo-буфере.

localReloadPhase = 0;
localReloadDeadline = getTimer() + 26000;
localReloadTab = false;
localReloadPID = "";
localReloadPin = false;
localReloadSource = "include \"sys.m\";\nsys := load Sys Sys->PATH;\ncount := 41;\nsys->print(\"%d\\n\", count);\nsys->sleep(2000);\n";


// EN: Observe the real desktop, editor and Watch owners while performing one action per phase.
// RU: Наблюдать рабочие окна и Watch, выполняя по одному действию на каждом этапе.
pollPairedDisLocalReload = function() {
    var editor = desktopEditors[desktopEditorActive];
    var watch = desktopWatch;
    var tab = watch.sourceGroup.active;
    var started = _root.startPairedDisReload(editor);
    var stopped = _root.primePairedDisReload(watch, tab);
    var checked = _root.verifyPairedDisReload(editor, watch, tab, "f0/636f756e74");
    if ((localReloadPhase == 8 || getTimer() > localReloadDeadline) && !desktopOpen && !desktopOutgoing) {
        var finished = _root.finishPairedDisReload(editor, watch, desktopDisDraft[0]);
    } else {
        var timer = setTimeout(_root.pollPairedDisLocalReload, 60);
    }
};


// EN: Set a line breakpoint in tab, then pin count in the resulting Watch snapshot.
// RU: Поставить точку в tab и закрепить count из снимка Watch после остановки.
primePairedDisReload = function(watch, tab) {
    var sent = false;
    if (localReloadPhase == 3 && watch.ready && tab.frame && tab.path == desktopDisDraft[0]) {
        localReloadTab = tab.tab;
        localReloadPhase = 31;
        sent = _root.changeDesktopDebugSourcePoint(tab, 4, 43, false);
    }
    if (localReloadPhase == 31 && desktopDisBreakpointRows.length) {
        localReloadPhase = 4;
        sent = desktopChromeCommands.push([1, 40, ""]);
    }
    if (localReloadPhase == 4 && watch.ready && watch.line == 4 && watch.paths["f0/636f756e74"]) {
        if (_root.showDesktopWatchPin(watch, "f0/636f756e74")) {
            localReloadPID = desktopDebugTask;
            localReloadPin = watch.pinned[0];
            localReloadPhase = 5;
            sent = _root.openDesktopDebugSourceEditor(tab, 1);
        }
    }
};


// EN: Create, fill and start the unnamed test document.
// RU: Создать, заполнить и запустить неназванный тестовый документ.
startPairedDisReload = function(editor) {
    var sent = false;
    if (localReloadPhase == 0 && desktopReady && !desktopOpen) {
        sent = desktopChromeCommands.push([1, 28, ""]);
        localReloadPhase = 1;
    }
    if (localReloadPhase == 1 && editor && editor.frame && editor.language == "limbo" && !editor.path) {
        localReloadPhase = 2;
        sent = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, localReloadSource], false);
    }
    if (localReloadPhase == 2 && editor.frame[2].indexOf("count := 41") >= 0 && !editor.pending) {
        localReloadPhase = 3;
        sent = desktopChromeCommands.push([1, 64, ""]);
    }
};


// EN: Finish with the normal desktop shutdown request and report any stalled phase.
// RU: Завершить штатным запросом закрытия и сообщить этап, на котором не было ответа.
finishPairedDisReload = function(editor, watch, path) {
    if (localReloadPhase != 8) {
        trace("FAIL local Dis reload phase " + localReloadPhase + " / " + path + " / " + watch.line +
            " / " + editor.attachedEdit.status + " / " + desktopDebugTask + " / " + desktopDisBreakpointRows.length);
    }
    var quit = desktopChromeCommands.push([1, 7, ""]);
};


// EN: Apply an insertion, resume, and wait for the relocated source stop in the same tab.
// RU: Применить вставку, продолжить и дождаться перенесённой точки в той же вкладке.
verifyPairedDisReload = function(editor, watch, tab, count) {
    if (localReloadPhase == 5 && editor && editor.attachedEdit.local && editor.frame && !editor.pending &&
        !editor.queue.length && editor.frame[5][4] == 0) {
        localReloadPhase = 6;
        var staged = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, "# applied from memory\n"], false);
        var applied = _root.applyDesktopAttachedEdit(editor);
    }
    if (localReloadPhase == 6 && editor.attachedEdit.status == "Applied") {
        localReloadPhase = 7;
        var resumed = desktopChromeCommands.push([1, 40, ""]);
    }
    if (localReloadPhase == 7 && desktopDebugTask != localReloadPID && watch.ready && watch.line == 5 &&
        watch.pinned[0] == localReloadPin && watch.paths[count] && tab.tab == localReloadTab &&
        tab.debugText.indexOf("# applied from memory") == 0) {
        trace("PASS paired Limbo Apply rebuilt an unnamed buffer and retained its tab, Watch pin and breakpoint");
        localReloadPhase = 8;
    }
};

localReloadTimer = setTimeout(_root.pollPairedDisLocalReload, 60);
