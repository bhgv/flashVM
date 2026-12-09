// Copyright (c) 2026 bhgv
// EN: Apply source revisions and assert that the replacement Dis task restores Watch ranges.
// RU: Применять ревизии исходника и проверять восстановление диапазонов Watch в новой задаче Dis.


// EN: Open the ordinary editor for watch once, then apply both source revisions through editor's worker.
// RU: Один раз открыть штатный редактор для watch, затем применить обе ревизии через поток editor.
applyPairedDisWatchEdit = function(watch, editor) {
    if (pagedWatchPhase == 7 && watch.sourceGroup.active.frame && desktopReady && !desktopOpen && !desktopOutgoing) {
        pagedWatchPhase = 8;
        if (pagedWatchRebuilds == 0) {
            var opened = _root.openDesktopDebugSourceEditor(watch.sourceGroup.active, 1);
        } else {
            var moved = _root.centerDesktopSourceLine(editor, 1);
        }
    }
    if (pagedWatchPhase == 8 && editor.attachedEdit.local && editor.frame[5][4] == 0 && !editor.pending &&
        !editor.queue.length && !desktopEditorBarrier) {
        pagedWatchPhase = 9;
        pagedWatchEdit = "# rebuild " + (pagedWatchRebuilds + 1) + "\n";
        var edited = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, pagedWatchEdit], false);
        var applied = _root.applyDesktopAttachedEdit(editor);
    }
    if (pagedWatchPhase == 9 && editor.attachedEdit.status == "Applied" &&
        editor.frame[2].indexOf(pagedWatchEdit) == 0 && !editor.pending && !editor.queue.length &&
        desktopReady && !desktopOpen && !desktopOutgoing) {
        if (pagedWatchRebuilds == 0) {
            pagedWatchPhase = 10;
            var stepped = desktopChromeCommands.push([1, 41, ""]);
        } else {
            pagedWatchPhase = 11;
            var resumed = desktopChromeCommands.push([1, 40, ""]);
        }
    }
};


// EN: Resume watch's replacement from its entry and require both ranges with the same card and tab.
// RU: Продолжить новую задачу watch со входа и проверить оба диапазона, прежнюю карточку и вкладку.
verifyPairedDisWatchReplacement = function(watch) {
    var tab = watch.sourceGroup.active;
    if (pagedWatchPhase == 10 && watch.ready && watch.taskId != pagedWatchTask && watch.taskId &&
        watch.stopToken && tab.tab == pagedWatchTab && tab.debugText.indexOf(pagedWatchEdit) == 0 &&
        !watch.paths[pagedWatchElement] && !desktopOpen && !desktopOutgoing) {
        pagedWatchPhase = 11;
        var resumed = desktopChromeCommands.push([1, 40, ""]);
    }
    if (pagedWatchPhase == 11 && watch.ready && watch.taskId != pagedWatchTask && watch.line == pagedWatchLine + 1 &&
        tab.tab == pagedWatchTab && tab.debugText.indexOf(pagedWatchEdit) == 0 && watch.pinned[0] == pagedWatchPin &&
        watch.paths[pagedWatchElement][0][4] == "0x40c" && watch.paths[pagedWatchTail][0][4] == "0x414") {
        if (pagedWatchRebuilds == 0) {
            pagedWatchRebuilds = 1;
            pagedWatchLine = watch.line;
            pagedWatchTask = watch.taskId;
            pagedWatchPhase = 7;
        } else {
            trace("PASS paired Dis Watch restored the pinned range and source tab after Apply, Step and Continue");
            pagedWatchPhase = 12;
        }
    }
};
