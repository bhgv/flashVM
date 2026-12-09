// Copyright (c) 2026 bhgv
// EN: Apply an edited root and read a second unsaved include revision at the replacement stop.
// RU: Применить правки корня и прочитать вторую несохранённую ревизию include в новой остановке.


// EN: Change the named include next to the exact root editor used by Apply.
// RU: Изменить именованный include рядом с редактором корня, открытым для Apply.
revisePairedDisWorkspaceInclude = function() {
    var at = 1;
    var updated = false;
    while (!updated && at < desktopEditors.length) {
        var include = desktopEditors[at];
        if (include.path == workspaceDebugInclude && !include.pending && !include.queue.length) {
            var selected = _root.queueDesktopEditorJob(include, ["select", 0, 14], false);
            var edited = _root.queueDesktopEditorJob(include, ["key", 0, false, false, "Seed: con 79;\n"], false);
            updated = true;
        }
        at = at + 1;
    }
    return updated;
};


// EN: Rebuild without saving, then check the new task, relocated condition and refreshed Watch.
// RU: Пересобрать без записи и проверить новую задачу, перенесённое условие и обновлённый Watch.
applyPairedDisWorkspace = function(watch, draft) {
    var editor = desktopEditors[desktopDisDraft[2]];
    if (workspaceDebugPhase == 11 && editor.attachedEdit.local && editor.frame[5][4] == 0 &&
        !editor.pending && !editor.queue.length && _root.revisePairedDisWorkspaceInclude()) {
        workspaceDebugPhase = 12;
        var edited = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, "# local rebuild\n"], false);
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
