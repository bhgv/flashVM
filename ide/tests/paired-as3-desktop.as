// Copyright (c) 2026 bhgv
// EN: Drive AS3 workspace builds through the ordinary shelf and view.
// RU: Проверить сборку проекта AS3 через штатную полку и представление.

as3DesktopPhase = 0; // Current workspace scenario.
as3DesktopDeadline = getTimer() + 50000; // Bound all asynchronous UI exchanges.
as3DesktopEntry = "/Project.as3";
as3DesktopLibrary = "/project/price.as3";
as3DesktopSource = false; // Live dependency editor.
as3ApplyGuest = false; // Old stopped VM until the new image is admitted.
as3ApplyWatch = false; // Same Watch graph owner across rebuild.
as3ApplyGroup = false; // Same file tabs and source history across rebuild.
as3ApplyDraft = false; // Exact writable buffer opened from the linked stop.


// EN: Change the dependency in its own editor, keeping its VFS bytes frozen.
// RU: Изменить зависимость в её редакторе и сохранить исходные байты VFS.
replaceAs3DesktopLibrary = function(expression, editor, extraLine) {
    editor = editor || as3DesktopSource;
    var selected = _root.queueDesktopEditorJob(editor, ["select", 0, editor.frame[2].length], false);
    var source = "package project {\n    public function price(value:Number):Number {\n";
    if (extraLine) {
        source = source + "        // Applied in the debugger\n";
    }
    source = source + "        var total:Number = " + expression + ";\n        return total;\n    }\n}\n";
    var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, source], false);
};


// EN: Use accepted snapshots to select Build, Test and Debug in their ordinary order.
// RU: Использовать принятые снимки для штатных команд Build, Test и Debug.
driveAS3Desktop = function(editor) {
    if (as3DesktopPhase == 0 && editor.path == as3DesktopEntry) {
        as3DesktopPhase = 1;
        var tested = desktopChromeCommands.push([1, 62, ""]);
    }
    if (as3DesktopPhase == 2) {
        as3DesktopPhase = 3;
        var opened = desktopChromeCommands.push([7, 0, as3DesktopLibrary]);
    }
    if (as3DesktopPhase == 3 && editor.path == as3DesktopLibrary) {
        as3DesktopSource = editor;
        as3DesktopPhase = 4;
        var broken = _root.replaceAs3DesktopLibrary("value +");
    }
    if (as3DesktopPhase == 4 && editor.frame[2].indexOf("value +;") >= 0 && !editor.pending) {
        as3DesktopPhase = 5;
        var opened = desktopChromeCommands.push([7, 0, as3DesktopEntry]);
    }
    if (as3DesktopPhase == 5 && editor.path == as3DesktopEntry) {
        as3DesktopPhase = 6;
        var built = desktopChromeCommands.push([1, 3, ""]);
    }
    var mark = editor.pane._desktopCompileMark;
    if (as3DesktopPhase == 6 && editor.path == as3DesktopLibrary && mark && mark[1] == 3 &&
        editor.pane.compileError._desktopDiagnosticTip) {
        trace("PASS AS3 Build marked the unsaved dependency's compiler error");
        as3DesktopPhase = 7;
        var fixed = _root.replaceAs3DesktopLibrary("value + 19");
        var opened = desktopChromeCommands.push([7, 0, as3DesktopEntry]);
        var built = desktopChromeCommands.push([1, 3, ""]);
    }
    var log = _root.desktopRootWindow(2).body.text;
    if (as3DesktopPhase == 7 && editor.path == as3DesktopEntry && log.indexOf("Build status=0 stage=0") >= 0) {
        trace("PASS AS3 Build compiled the corrected project");
        as3DesktopPhase = 8;
        var changed = _root.replaceAs3DesktopLibrary("value + 40");
        var tested = desktopChromeCommands.push([1, 62, ""]);
    }
    if (as3DesktopPhase == 9 && editor.path == as3DesktopEntry) {
        as3DesktopPhase = 10;
        var launched = desktopChromeCommands.push([1, 64, ""]);
    }
    var observed = _root.observeAS3DesktopDebug();
    if (as3DesktopPhase == 11 && editor.path == "/Project.swlp") {
        as3DesktopPhase = 12;
        var opened = desktopChromeCommands.push([7, 0, as3DesktopEntry]);
    }
    if (as3DesktopPhase == 12 && editor.path == as3DesktopEntry) {
        as3DesktopPhase = 13;
        var built = desktopChromeCommands.push([1, 3, ""]);
    }
    if (as3DesktopPhase == 13 && editor.path == "/Project.swlp" && mark &&
        mark[1] == 1 && mark[4].indexOf("unknown scene plan version") >= 0) {
        trace("PASS AS3 Build marked the rejected SWL plan");
        as3DesktopPhase = 14;
    }
};


// EN: Report only state from the real scenario when its clock expires.
// RU: При истечении времени сообщить состояние реального сценария.
reportAS3Desktop = function(editor) {
if (as3DesktopPhase != 14) {
    trace("FAIL AS3 desktop phase " + as3DesktopPhase + " / " + editor.path);
    trace(_root.desktopRootWindow(2).body.text);
    trace(desktopProgramMovie.sceneNotice);
    trace("project " + desktopProgramMovie.movieProject + " / draft " + as3ApplyDraft.number);
    trace(as3ApplyDraft.message);
        var diagnostics = _root.reportAS3DesktopApply(desktopProgramMovie);
}
};


// EN: Give each editor and playback owner time to acknowledge commands.
// RU: Давать владельцам редакторов и плеера время подтвердить команды.
pollAs3Desktop = function() {
    var editor = desktopEditors[desktopEditorActive];
    var idle = desktopReady && !desktopOpen && !desktopOutgoing && !desktopEditorBarrier;
    if (idle && editor.frame) {
        var driven = _root.driveAS3Desktop(editor);
    }
    if ((as3DesktopPhase == 14 || getTimer() > as3DesktopDeadline) && idle) {
        var reported = _root.reportAS3Desktop(editor);
        // EN/RU: Discard the private test revision. / Сбросить тестовую ревизию.
        desktopOutgoing = "fvd1:000000010000000100010003000000010000000000000000";
    } else {
        var timer = setTimeout(_root.pollAs3Desktop, 60);
    }
};

as3DesktopTimer = setTimeout(_root.pollAs3Desktop, 60);
