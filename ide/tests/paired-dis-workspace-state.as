// Copyright (c) 2026 bhgv
// EN: Persist a real Dis source tab, Watch card and authored conditional point.
// RU: Сохранить вкладку, карточку Watch и авторскую условную точку реальной Dis.


// EN: Save and restore only after the actual retained stop and its display are confirmed.
// RU: Сохранить и восстановить состояние после подтверждения реальной остановки и её экрана.
verifyPairedDisWorkspaceState = function(watch, draft) {
    var count = "f0/636f756e74";
    if (workspaceDebugPhase == 6 && watch.ready && watch.line == 47 && desktopDisDisplay.sceneMovie.image &&
        !desktopDisDisplay.movieTimer && watch.paths[count][0][4] == "0x49") {
        if (_root.showDesktopWatchPin(watch, count)) {
            workspaceDebugPhase = 7;
            watch.pinned[0].position = [43, 61];
            var selection = _root.queueDesktopEditorJob(draft, ["select", 12, 14], false);
            var scroll = _root.queueDesktopEditorJob(draft, ["scrollTo", 20], false);
        }
    }
    if (workspaceDebugPhase == 7 && draft.frame[7] == 20 && !draft.pending) {
        workspaceDebugPhase = 8;
        var saved = _root.encodeDesktopDebugState(watch);
        workspaceDebugPosition = draft.tab.position.join("|");
        var written = _root.runDesktopDebugStateFile(watch, "/dis.fvmdebug", true, saved);
    }
    if (workspaceDebugPhase == 8 && watch.stateNote == "Debug state saved.") {
        workspaceDebugPhase = 9;
        var cleared = _root.changeDesktopDebugSourcePoint(draft, 47, 44, false);
        var hidden = _root.hideDesktopDebugTabs(watch.sourceGroup, false);
        watch.pinned = [];
    }
    if (workspaceDebugPhase == 9 && !desktopDisBreakpointRows.length) {
        workspaceDebugPhase = 10;
        var read = _root.runDesktopDebugStateFile(watch, "/dis.fvmdebug", false, "");
    }
    if (workspaceDebugPhase == 10 && watch.stateNote == "Views restored. Breakpoint commands queued." &&
        draft.frame[7] == 20 && draft.tab.position.join("|") == workspaceDebugPosition &&
        watch.pinned[0][0] == count && watch.pinned[0].position[0] == 43 &&
        desktopDisBreakpointRows[0][2] == workspaceDebugCondition) {
        workspaceDebugPrevious = watch.taskId;
        workspaceDebugPhase = 11;
        var editor = _root.openDesktopDebugSourceEditor(draft, 1);
    }
};
