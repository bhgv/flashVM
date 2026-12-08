// Copyright (c) 2026 bhgv
// EN: Open embedded SWD text and set an attached condition before the first run.
// RU: Открыть встроенный текст SWD и установить условие перед первым запуском.

catalogPhase = 0; // Current expected desktop state.
catalogDeadline = getTimer() + 23000; // Time limit for the real IPC and editor publications.


// EN: Drive the public toolbar and breakpoint input against the separate player.
// RU: Использовать штатные команды и поле условия для отдельного плеера.
pollPairedDebugCatalog = function() {
    var watch = desktopWatch;
    var group = watch.sourceGroup;
    var draft = group.active;
    if (desktopReady && catalogPhase == 0) {
        var attached = desktopChromeCommands.push([1, 37, ""]);
        catalogPhase = 1;
    }
    if (catalogPhase == 1 && group.tabs.length == 2 && draft.frame && !watch.ready) {
        var chosen = _root.pressDesktopDebugTab(draft, 6);
        catalogPhase = 2;
    }
    if (catalogPhase == 2 && draft.frame && draft.debugText == "trace(42);") {
        trace("PASS attached debugger opened unexecuted embedded script before Start");
        var chosen = _root.pressDesktopDebugTab(draft, 5);
        catalogPhase = 3;
    }
    if (catalogPhase == 3 && draft.frame && draft.debugText.indexOf("profileProbe(node);") >= 0) {
        var opened = _root.openDesktopDebugCondition(draft, 3);
        var typed = _root.handleDesktopDebugConditionKey(4, 0, 0, "node.number > 70", false);
        var entered = _root.handleDesktopDebugConditionKey(1, 13, 1, "", false);
        catalogPhase = 4;
    }
    if (catalogPhase == 4 && _root.desktopBreakpointLines(draft.path).l3 == 3) {
        var resumed = desktopChromeCommands.push([1, 40, ""]);
        catalogPhase = 5;
    }
    if (catalogPhase == 5 && watch.ready && watch.line == 3 && group.tabs.length == 2) {
        trace("PASS attached debugger stopped on a source condition with both tabs retained");
        catalogPhase = 6;
    }
    if (catalogPhase < 6 && getTimer() < catalogDeadline) {
        var timer = setTimeout(_root.pollPairedDebugCatalog, 40);
    } else {
        if (catalogPhase != 6) {
            trace("FAIL attached catalog phase " + catalogPhase + " tabs " + group.tabs.length +
                " source " + draft.path + " detail " + draft.message + " line " + watch.line +
                " frame " + !!draft.frame + " task " + !!draft.task + " read " + !!draft.check +
                " ready " + watch.ready + " text " + draft.debugText.length +
                " pending " + !!draft.pending + " catalog " + draft.tab.embedded);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};
catalogTimer = setTimeout(_root.pollPairedDebugCatalog, 40); // First desktop readiness probe.
