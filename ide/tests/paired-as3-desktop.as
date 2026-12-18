// Copyright (c) 2026 bhgv
// EN: Drive AS3 workspace builds through the ordinary shelf and view.
// RU: Проверить сборку проекта AS3 через штатную полку и представление.

as3DesktopPhase = 0; // Current workspace scenario.
as3DesktopDeadline = getTimer() + 42000; // Bound all asynchronous UI exchanges.
as3DesktopEntry = "/Project.as3";
as3DesktopLibrary = "/project/price.as3";
as3DesktopSource = false; // Live dependency editor.


// EN: Change the dependency in its own editor, keeping its VFS bytes frozen.
// RU: Изменить зависимость в её редакторе и сохранить исходные байты VFS.
replaceAs3DesktopLibrary = function(expression) {
    var editor = as3DesktopSource;
    var selected = _root.queueDesktopEditorJob(editor, ["select", 0, editor.frame[2].length], false);
    var source = "package project {\n    public function price(value:Number):Number {\n" +
        "        return " + expression + ";\n    }\n}\n";
    var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, source], false);
};


// EN: Observe the console output from the actual standalone movie.
// RU: Наблюдать вывод консоли отдельного фильма.
var as3DesktopOutput = _root.updateDesktopSVGTestOutput;
updateDesktopSVGTestOutput = function(editor, text) {
    var shown = _root.as3DesktopOutput(editor, text);
    if (editor.movieStandalone && !editor.sceneDebug) {
        if (as3DesktopPhase == 1 && text.indexOf("10") >= 0) {
            trace("PASS AS3 Test used the unopened VFS dependency");
            as3DesktopPhase = 2;
        }
        if (as3DesktopPhase == 8 && text.indexOf("42") >= 0) {
            trace("PASS AS3 Run used the unsaved dependency");
            as3DesktopPhase = 9;
        }
    }
};


// EN: Use accepted snapshots to select Build, Test and Debug in their ordinary order.
// RU: Использовать принятые снимки для штатных команд Build, Test и Debug.
pollAs3Desktop = function() {
    var editor = desktopEditors[desktopEditorActive];
    var idle = desktopReady && !desktopOpen && !desktopOutgoing && !desktopEditorBarrier;
    if (idle && editor.frame) {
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
        var movie = desktopProgramMovie;
        var guest = movie.sceneMovie;
        if (as3DesktopPhase == 10 && movie.sceneDebug && guest.debugStop && guest.debugLine) {
            if (movie.movieSourcePaths[guest.debugUnit] == as3DesktopLibrary) {
                var reader = movie.movieSourceGroup.active;
                if (reader.frame && reader.debugText.indexOf("value + 40") >= 0 && movie.movieWatch.ready) {
                    trace("PASS AS3 Debug stepped into the unsaved linked source");
                    as3DesktopPhase = 11;
                    var opened = desktopChromeCommands.push([7, 0, "/Project.swlp"]);
                }
            } else {
                var next = _root.controlDesktopMovieDebug(movie, 3);
            }
        }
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
    }
    if ((as3DesktopPhase == 14 || getTimer() > as3DesktopDeadline) && idle) {
        if (as3DesktopPhase != 14) {
            trace("FAIL AS3 desktop phase " + as3DesktopPhase + " / " + editor.path + " / " +
                _root.desktopRootWindow(2).body.text);
        }
        // EN/RU: Discard the private test revision. / Сбросить тестовую ревизию.
        desktopOutgoing = "fvd1:000000010000000100010003000000010000000000000000";
    } else {
        var timer = setTimeout(_root.pollAs3Desktop, 60);
    }
};

as3DesktopTimer = setTimeout(_root.pollAs3Desktop, 60);
