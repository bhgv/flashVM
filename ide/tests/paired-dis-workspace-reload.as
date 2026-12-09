// Copyright (c) 2026 bhgv
// EN: Apply an edited root and read a second unsaved include revision at the replacement stop.
// RU: Применить правки корня и прочитать вторую несохранённую ревизию include в новой остановке.


workspaceDebugHeldStop = ""; // Exact stop key before the refused replacement.


// EN: Change the named include next to the exact root editor used by Apply.
// RU: Изменить именованный include рядом с редактором корня, открытым для Apply.
revisePairedDisWorkspaceInclude = function(text) {
    var at = 1;
    var updated = false;
    while (!updated && at < desktopEditors.length) {
        var include = desktopEditors[at];
        if (include.path == workspaceDebugInclude && !include.pending && !include.queue.length) {
            var selected = _root.queueDesktopEditorJob(include, ["select", 0, include.frame[2].length], false);
            var edited = _root.queueDesktopEditorJob(include, ["key", 0, false, false, text], false);
            updated = true;
        }
        at = at + 1;
    }
    return updated;
};


// EN: Reject a broken include, then rebuild and check the new task and existing debug state.
// RU: Отклонить ошибочный include, затем пересобрать и проверить новую задачу и состояние отладки.
applyPairedDisWorkspace = function(watch, draft) {
    var editor = desktopEditors[desktopDisDraft[2]];
    if (workspaceDebugPhase == 11 && editor.attachedEdit.local && editor.frame[5][4] == 0 &&
        !editor.pending && !editor.queue.length && _root.revisePairedDisWorkspaceInclude("Seed: con ;\n")) {
        workspaceDebugHeldStop = watch.disStop;
        workspaceDebugPhase = 30;
        var edited = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, "# local rebuild\n"], false);
        var applied = _root.applyDesktopAttachedEdit(editor);
    }
    if (workspaceDebugPhase == 30 && editor.attachedEdit.status == "Applied" && !editor.pending && !editor.queue.length) {
        workspaceDebugPhase = 31;
        var stepped = desktopChromeCommands.push([1, 41, ""]);
    }
    var active = desktopEditors[desktopEditorActive];
    var mark = active.pane._desktopCompileMark;
    if (workspaceDebugPhase == 31 && active.path == workspaceDebugInclude && mark && mark[1] == 1 &&
        mark[2] == 10 && mark[3] == 11 && active.pane.compileError._desktopDiagnosticTip &&
        watch.ready && watch.disStop == workspaceDebugHeldStop && watch.taskId == workspaceDebugPrevious &&
        watch.line == 47 && draft.debugText.indexOf("# local rebuild") < 0 &&
        _root.revisePairedDisWorkspaceInclude("Seed: con 79;\n")) {
        trace("PASS refused Dis rebuild marked the exact include and kept the previous stop");
        workspaceDebugPhase = 32;
    }
    if (workspaceDebugPhase == 32 && active.frame[2].indexOf("Seed: con 79;") == 0 && !active.pending) {
        workspaceDebugPhase = 33;
        var opened = desktopChromeCommands.push([7, 0, workspaceDebugPath]);
    }
    if (workspaceDebugPhase == 33 && active == editor && !editor.pending && !editor.queue.length) {
        workspaceDebugPhase = 12;
        var applied = _root.applyDesktopAttachedEdit(editor);
    }
    if (workspaceDebugPhase == 12 && editor.attachedEdit.status == "Applied" && !editor.pending && !editor.queue.length) {
        workspaceDebugPhase = 13;
        var resumed = desktopChromeCommands.push([1, 40, ""]);
    }
    if (workspaceDebugPhase == 13 && watch.ready && watch.taskId != workspaceDebugPrevious && watch.line == 48 &&
        draft.debugText.indexOf("# local rebuild") == 0 && watch.paths["f0/636f756e74"][0][4] == "0x4f" &&
        watch.pinned[0].position[0] == 43 && desktopDisBreakpointRows[0][2] == workspaceDebugCondition) {
        trace("PASS Dis workspace includes, synchronized SWF, saved viewport and Apply rebuild");
        workspaceDebugPhase = 14;
    }
};
