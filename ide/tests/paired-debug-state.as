// Copyright (c) 2026 bhgv
// EN: Save a real stopped movie's debugger view, discard it and restore it from disk.
// RU: Сохранить вид отладки остановленного ролика, сбросить его и восстановить с диска.

stateTestPhase = 0;
stateTestStart = getTimer();


// EN: Preserve a conditional point, a scrolled tab and an independent Watch card.
// RU: Сохранить условную точку, прокрученную вкладку и отдельную карточку Watch.
pollPairedDebugState = function() {
    var editor = desktopSVG[1];
    var watch = editor.movieWatch;
    var group = editor.movieSourceGroup;
    var draft = group.active;
    if (stateTestPhase == 0 && editor.frame && desktopReady) {
        var started = _root.testDesktopSVGMovie(editor, 0, true);
        stateTestPhase = 1;
    }
    if (stateTestPhase == 1 && watch.ready && draft.frame) {
        var set = _root.putDesktopMoviePoint(editor, 1, 10, true, false, "payload.count >= 6");
        var selected = _root.queueDesktopEditorJob(draft, ["select", 20, 32], false);
        var scrolled = _root.queueDesktopEditorJob(draft, ["scrollTo", 10], false);
        var pin = ["f0/7061796c6f6164", "payload | данные", "test:frame"];
        pin.position = [43, 61];
        pin.folded = true;
        watch.pinned = [pin];
        watch.formats["test:frame/f0/7061796c6f6164"] = "Hex";
        watch.mode = 2;
        stateTestPhase = 2;
    }
    if (stateTestPhase == 2 && editor.moviePoints[0][3] && draft.frame[7] == 10) {
        var record = _root.encodeDesktopDebugState(watch);
        stateTestPosition = draft.tab.position.join("|");
        var saved = _root.runDesktopDebugStateFile(watch, "/session.fvmdebug", true, record);
        stateTestPhase = 3;
    }
    if (stateTestPhase == 3 && !watch.stateTask && watch.stateNote == "Debug state saved.") {
        var clear = _root.putDesktopMoviePoint(editor, 1, 10, false, false, "");
        var reset = _root.hideDesktopDebugTabs(group, false);
        watch.pinned = [];
        var loaded = _root.runDesktopDebugStateFile(watch, "/session.fvmdebug", false, "");
        stateTestPhase = 4;
    }
    if (stateTestPhase == 4 && !watch.stateTask && watch.stateNote == "Debug state restored." &&
        draft.frame[7] == 10 && watch.pinned[0].position[0] == 43 &&
        watch.pinned[0][1] == "payload | данные" && watch.pinned[0].folded &&
        editor.moviePoints[0][3] && editor.moviePoints[0][4] == "payload.count >= 6" &&
        group.tabs.length == 2 && group.active.tab[0] == 0 && group.active.tab.position.join("|") == stateTestPosition) {
        trace("PASS debug state restored source viewport, Watch display and conditional point");
        stateTestPhase = 5;
    }
    if (stateTestPhase != 5 && getTimer() - stateTestStart < 17000) {
        var next = setTimeout(_root.pollPairedDebugState, 30);
    } else {
        if (stateTestPhase != 5) {
            trace("FAIL debug state phase " + stateTestPhase + " " + watch.stateNote + " scroll " + draft.frame[7] +
                " point " + editor.moviePoints[0] + " tab " + draft.tab.position + " pin " + watch.pinned[0] +
                " notice " + editor.sceneNotice + " debug " + editor.movieDebugText + " output " + editor.movieOutput);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};
stateTestTimer = setTimeout(_root.pollPairedDebugState, 30);
