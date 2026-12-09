// Copyright (c) 2026 bhgv
// EN: Read, pin and edit an uncopied Dis array element from the real paired Watch window.
// RU: Дочитать, закрепить и исправить элемент массива Dis из штатного парного окна Watch.

pagedWatchPhase = 0; // Current observer action.
pagedWatchDeadline = getTimer() + 20000; // Time limit for the full interactive test.
pagedWatchRoot = "f0/73616d706c6573"; // samples
pagedWatchElement = "f0/73616d706c6573/5b33365d"; // samples[36]
pagedWatchNeighbor = "f0/73616d706c6573/5b33355d"; // samples[35]
pagedWatchStop = ""; // Exact original stop and frame key.
pagedWatchPin = false; // Card identity before write and resume.



// EN: Drive an editor opened on the test fixture to the loop breakpoint.
// RU: Довести открытый исходник теста до точки останова в цикле.
startPairedDisWatchPages = function(watch) {
    var editor = desktopEditors[desktopEditorActive];
    if (pagedWatchPhase == 0 && desktopReady && !desktopOpen && editor.frame && editor.path == "/paged_watch_target.b") {
        pagedWatchPhase = 1;
        var launched = desktopChromeCommands.push([1, 64, ""]);
    }
    if (pagedWatchPhase == 1 && watch.ready && watch.sourceGroup.active.frame && desktopDisDraft[0]) {
        pagedWatchPhase = 2;
        var point = _root.changeDesktopDebugSourcePoint(watch.sourceGroup.active, 26, 43, false);
    }
    if (pagedWatchPhase == 2 && desktopDisBreakpointRows.length) {
        pagedWatchPhase = 3;
        var resumed = desktopChromeCommands.push([1, 40, ""]);
    }
};


// EN: Open the array's row action, then pin and edit its newly available leaf.
// RU: Вызвать действие строки массива, затем закрепить и исправить дочитанный элемент.
editPairedDisWatchPage = function(watch) {
    if (pagedWatchPhase == 3 && watch.ready && watch.line == 26 && watch.paths[pagedWatchRoot]) {
        var row = [watch.paths[pagedWatchRoot][0], pagedWatchRoot];
        var labels = _root.desktopWatchRowActions(watch, row);
        if (labels.join("|").indexOf("Read more fields") >= 0 && !watch.paths[pagedWatchElement]) {
            pagedWatchStop = watch.stopToken;
            pagedWatchPhase = 4;
            var read = _root.applyDesktopWatchRowAction(watch, row, "Read more fields", false);
        }
    }
    if (pagedWatchPhase == 4 && watch.stopToken == pagedWatchStop && watch.paths[pagedWatchElement][0][4] == "0x40c") {
        var row = [watch.paths[pagedWatchElement][0], pagedWatchElement];
        var pane = _root.desktopRootWindow(watch.slot);
        if (_root.desktopDisWatchEditable(watch, row) && _root.showDesktopWatchPin(watch, pagedWatchElement)) {
            pagedWatchPin = watch.pinned[0];
            pagedWatchPhase = 5;
            var shown = _root.openDesktopWatchValue(watch, row, pane);
            desktopDebugCondition.text = "1400";
            var applied = _root.applyDesktopWatchValue(desktopDebugCondition);
        }
    }
};


// EN: Require refresh on the write and automatic replay with change highlighting on the next stop.
// RU: Проверить обновление после записи и дочитывание с подсветкой на следующей остановке.
verifyPairedDisWatchPages = function(watch) {
    var value = watch.paths[pagedWatchElement][0][4];
    var kept = watch.pinned[0] == pagedWatchPin && watch.changed[pagedWatchElement] &&
        !watch.changed[pagedWatchNeighbor];
    if (pagedWatchPhase == 5 && kept && watch.stopToken == pagedWatchStop && value == "0x578") {
        pagedWatchPhase = 6;
        var resumed = desktopChromeCommands.push([1, 40, ""]);
    }
    if (pagedWatchPhase == 6 && kept && watch.stopToken != pagedWatchStop && watch.line == 26 && value == "0x579") {
        trace("PASS paired Dis Watch loaded, edited and highlighted the pinned array element");
        pagedWatchPhase = 7;
    }
};


// EN: Sample live state between normal UI operations and quit through the shelf command.
// RU: Читать состояние между штатными действиями интерфейса и завершать через меню.
pollPairedDisWatchPages = function() {
    var watch = desktopWatch;
    var started = _root.startPairedDisWatchPages(watch);
    var edited = _root.editPairedDisWatchPage(watch);
    var verified = _root.verifyPairedDisWatchPages(watch);
    if ((pagedWatchPhase == 7 || getTimer() > pagedWatchDeadline) && !desktopOpen && !desktopOutgoing) {
        if (pagedWatchPhase != 7) {
            var detail = _root.describePairedDisWatchPages(watch);
            trace("FAIL Dis Watch paging phase " + pagedWatchPhase + " / " + detail);
        }
        var quit = desktopChromeCommands.push([1, 7, ""]);
    } else {
        var timer = setTimeout(_root.pollPairedDisWatchPages, 60);
    }
};


// EN: Report the last visible sample and page state when an assertion times out.
// RU: При истечении времени вывести последний снимок и состояние страницы.
describePairedDisWatchPages = function(watch) {
    var array = watch.paths[pagedWatchRoot][0];
    var element = watch.paths[pagedWatchElement][0];
    return watch.line + " / " + watch.stopToken + " / " + pagedWatchStop + " / " + array[1] + " / " + array[4] +
        " / " + watch.pageRows + " / " + watch.pageCursor[array[1]] + " / " + element[4] + " / " +
        watch.pagePending[0] + " / " + watch.pageNote;
};

pagedWatchTimer = setTimeout(_root.pollPairedDisWatchPages, 60); // First observation.
