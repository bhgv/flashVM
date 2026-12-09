// Copyright (c) 2026 bhgv
// EN: Drive an unsaved Limbo include and a playback-only SWF from the actual desktop.
// RU: Проверить несохранённый include Limbo и проигрывание SWF на рабочем столе.

workspaceDebugPhase = 0; // Current integration step.
workspaceDebugDeadline = getTimer() + 40000; // Bound all UI and file round trips.
workspaceDebugPath = "/workspace_debug.b"; // Local build entry.
workspaceDebugInclude = "/values.m"; // Named buffer over a different on-disk value.
workspaceDebugCondition = "count >= 73"; // Authored condition for the selected source line.
workspaceDebugPosition = ""; // Exact persisted source viewport.
workspaceDebugPrevious = ""; // Original task identity before the rebuild.
workspaceDebugDiagnostic = ""; // First rendered diagnostic serial, before F8 revisits it.


// EN: Build with a broken draft include, then run with a corrected unsaved revision.
// RU: Собрать с ошибкой в черновике include, затем запустить исправленную ревизию без записи.
startPairedDisWorkspace = function(editor) {
    if (workspaceDebugPhase == 0 && desktopReady && !desktopOpen && editor.frame && editor.path == workspaceDebugPath) {
        workspaceDebugPhase = 1;
        var opened = desktopChromeCommands.push([7, 0, workspaceDebugInclude]);
    }
    if (workspaceDebugPhase == 1 && editor.frame && editor.path == workspaceDebugInclude && !editor.pending) {
        workspaceDebugPhase = 2;
        var selected = _root.queueDesktopEditorJob(editor, ["select", 0, 14], false);
        var edited = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, "Seed: con ;\n"], false);
    }
    if (workspaceDebugPhase == 2 && editor.frame[2].indexOf("Seed: con ;") == 0 && !editor.pending) {
        workspaceDebugPhase = 20;
        var opened = desktopChromeCommands.push([7, 0, workspaceDebugPath]);
    }
    if (workspaceDebugPhase == 20 && editor.path == workspaceDebugPath && !desktopOpen && !desktopOutgoing) {
        workspaceDebugPhase = 21;
        var built = desktopChromeCommands.push([1, 3, ""]);
    }
    var mark = editor.pane._desktopCompileMark;
    var overlay = editor.pane.compileError;
    var located = editor.path == workspaceDebugInclude && mark && mark[1] == 1 &&
        mark[2] == 10 && mark[3] == 11 && overlay._desktopDiagnosticTip;
    if (workspaceDebugPhase == 21 && located && !desktopOpen && !desktopOutgoing) {
        workspaceDebugDiagnostic = mark[5];
        workspaceDebugPhase = 22;
        desktopOutgoing = "fvd1:000000040000000000000077000000010000000000000000";
    }
    if (workspaceDebugPhase == 22 && located && mark[5] != workspaceDebugDiagnostic && !editor.pending) {
        trace("PASS unsaved Limbo include showed its diagnostic and F8 revisited the span");
        workspaceDebugPhase = 23;
        var selected = _root.queueDesktopEditorJob(editor, ["select", 10, 10], false);
        var fixed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, "73"], false);
    }
    if (workspaceDebugPhase == 23 && editor.frame[2].indexOf("Seed: con 73;") == 0 && !editor.pending) {
        workspaceDebugPhase = 3;
        var opened = desktopChromeCommands.push([7, 0, workspaceDebugPath]);
    }
    if (workspaceDebugPhase == 3 && editor.path == workspaceDebugPath && !desktopOpen && !desktopOutgoing) {
        workspaceDebugPhase = 4;
        var launched = desktopChromeCommands.push([1, 64, ""]);
    }
};


// EN: Open the display at entry, proving it never schedules a tick before a Dis resume.
// RU: Открыть экран на входе и проверить, что такты не идут до продолжения Dis.
runPairedDisWorkspace = function(watch, draft) {
    if (workspaceDebugPhase == 4 && watch.ready && draft.frame && draft.path == workspaceDebugPath) {
        workspaceDebugPhase = 5;
        var opened = _root.openDesktopDisDisplay("/display.swf");
        var placed = desktopChromeCommands.push([1, 43, "if 47 " + draft.path + "\t" + workspaceDebugCondition]);
    }
    if (workspaceDebugPhase == 5 && desktopDisDisplay.sceneMovie && !desktopDisDisplay.movieTimer &&
        !desktopDisDisplay.sceneMovie.image && desktopDisBreakpointRows[0][2] == workspaceDebugCondition) {
        workspaceDebugPhase = 6;
        var resumed = desktopChromeCommands.push([1, 40, ""]);
    }
};


// EN: Observe UI acknowledgements and always request the usual desktop shutdown.
// RU: Наблюдать подтверждения интерфейса и завершать штатной командой рабочего стола.
pollPairedDisWorkspace = function() {
    var watch = desktopWatch;
    var draft = watch.sourceGroup.active;
    var start = _root.startPairedDisWorkspace(desktopEditors[desktopEditorActive]);
    var test = _root.runPairedDisWorkspace(watch, draft);
    var state = _root.verifyPairedDisWorkspaceState(watch, draft);
    var reload = _root.applyPairedDisWorkspace(watch, draft);
    if ((workspaceDebugPhase == 14 || getTimer() > workspaceDebugDeadline) && !desktopOpen && !desktopOutgoing) {
        if (workspaceDebugPhase != 14) {
            var editor = desktopEditors[desktopEditorActive];
            trace("FAIL Dis workspace phase " + workspaceDebugPhase + " / " + watch.line + " / " + watch.stateNote +
                " / " + editor.path + " / " + editor.pane._desktopCompileMark + " / " +
                desktopDebugTaskRows + " / " + _root.desktopRootWindow(2).body.text);
        }
        var quit = desktopChromeCommands.push([1, 7, ""]);
    } else {
        var timer = setTimeout(_root.pollPairedDisWorkspace, 60);
    }
};

workspaceDebugTimer = setTimeout(_root.pollPairedDisWorkspace, 60); // First observation.
