// Copyright (c) 2026 bhgv
// EN: Exercise the paired desktop's interactive Limbo run console.
// RU: Проверить интерактивную консоль запуска Limbo в парной IDE.


// EN: Press Run once the source editor has acquired focus.
// RU: Вызвать запуск, когда редактор исходника получил фокус.
function onDesktopRecord() {
    if (desktopWire.substr(21, 8) == "00010031" && desktopWire.indexOf("/test.as") >= 0) {
        desktopRunAction = 62;
        desktopRunMovie = true;
    }
    if (desktopWire.substr(21, 8) == "00010031" && desktopWire.indexOf("/debug.as") >= 0) {
        desktopRunAction = 64;
        desktopRunMovie = true;
    }
    if (desktopWire.substr(21, 8) == "00010031" && desktopWire.indexOf("/debug.b") >= 0) {
        desktopRunAction = 64;
        desktopRunDis = true;
    }
    if (!desktopRunPhase && desktopWire.substr(21, 8) == "00010023") {
        desktopRunPhase = 1;
        if (desktopRunDis) {
            desktopMovieDebugger = [];
            desktopMovieDebugger.sceneDebug = true;
        }
        var queued = desktopChromeCommands.push([1, desktopRunAction, ""]);
    }
    if (desktopRunDis && desktopRunPhase == 1 && desktopWatch.ready &&
        desktopDebugMenuAttached && !desktopMovieDebugger &&
        desktopWatch.path == "/debug.b" && desktopDisDraft && desktopDisDraft[0] == "/debug.b") {
        desktopRunPhase = 3;
        trace("PASS paired Limbo Debug started a paused task in the IDE VM");
        var finished = _root.closeDesktopRunTest();
    }
}


// EN: Drive keyboard input after the real terminal model publishes its first output.
// RU: Передать клавиатурный ввод после первой публикации вывода моделью терминала.
var desktopRunShellReply = _root.applyDesktopShellReply;
applyDesktopShellReply = function(terminal, view) {
    var rendered = _root.desktopRunShellReply(terminal, view);
    var log = view[1];
    if (terminal.focused && desktopRunPhase == 1 && log.indexOf("stderr ready") >= 0) {
        desktopRunPhase = 2;
        var typed = _root.handleDesktopShellKey(terminal, 4, 0, 0, "привет", false);
        var submitted = _root.handleDesktopShellKey(terminal, 1, 13, 1, "", false);
        var eof = _root.handleDesktopShellKey(terminal, 1, 68, 1, "", true);
    }
    if (desktopRunPhase == 2 && log.indexOf("stdout ready") >= 0 &&
        log.indexOf("answer привет") >= 0 && log.indexOf("program EOF") >= 0) {
        desktopRunPhase = 3;
        trace("PASS paired Limbo run console with input and both output streams");
        var finished = _root.closeDesktopRunTest();
    }
};


// EN: Observe a standalone Test movie through the production trace view.
// RU: Проверить отдельный ролик Test через штатное окно trace.
var desktopRunMovieOutput = _root.updateDesktopSVGTestOutput;
updateDesktopSVGTestOutput = function(editor, text) {
    var rendered = _root.desktopRunMovieOutput(editor, text);
    if (desktopRunMovie && desktopRunAction == 62 && desktopRunPhase == 1 &&
        editor.movieStandalone && text.indexOf("42") >= 0) {
        desktopRunPhase = 3;
        trace("PASS paired ActionScript Test produced trace output");
        var finished = _root.closeDesktopRunTest();
    }
};


// EN: Observe a retained source stop in the linked standalone SWF and SWD.
// RU: Проверить остановку на исходной строке отдельного SWF с его SWD.
var desktopRunDebugAdvance = _root.advanceDesktopSVGDebug;
advanceDesktopSVGDebug = function(editor) {
    var advanced = _root.desktopRunDebugAdvance(editor);
    var guest = editor.sceneMovie;
    if (desktopRunMovie && desktopRunAction == 64 && desktopRunPhase == 1 &&
        editor.movieStandalone && guest.debugStop && guest.debugLine > 0) {
        desktopRunPhase = 3;
        trace("PASS paired ActionScript Debug reached a source stop");
        var finished = _root.closeDesktopRunTest();
    }
};


// EN: Quit after the view acknowledging the launch has reached its input turn.
// RU: Выйти, когда снимок, подтверждающий запуск, завершит публикацию.
closeDesktopRunTest = function() {
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    } else {
        var retry = setTimeout(_root.closeDesktopRunTest, 50);
    }
};

desktopRunPhase = 0;
desktopRunAction = 62;
desktopRunMovie = false;
desktopRunDis = false;
