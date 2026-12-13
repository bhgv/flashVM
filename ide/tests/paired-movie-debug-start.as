// Copyright (c) 2026 bhgv
// EN: Start a scripted scene from the shelf with source symbols and then without them.
// RU: Запустить сцену со скриптом с полки отладки сначала с символами, затем без них.

debugStartSent = false;
debugStartResumed = false;
debugStartTime = getTimer(); // EN/RU: Limit for the paired exchange / начало отсчёта таймаута.


// EN: Simulate an empty SWD block in the scene linker's ready snapshot.
// RU: Подставить пустой блок SWD в готовом снимке линкера сцены.
if (debugStartWithoutSWD) {
    debugStartOriginalLaunch = _root.launchDesktopSVGGuest;
    launchDesktopSVGGuest = function(editor, snapshot) {
        var movieEnd = snapshot.indexOf("\n");
        var symbolsEnd = snapshot.indexOf("\n", movieEnd + 1);
        if (symbolsEnd > movieEnd + 1) {
            trace("PASS fixture removed SWD from the scripted movie");
        }
        var opened = _root.debugStartOriginalLaunch(editor,
            snapshot.substring(0, movieEnd + 1) + snapshot.substr(symbolsEnd));
    };
}


// EN: Dispatch the right-shelf command and require the expected initial debugger state.
// RU: Передать команду правой полки и проверить начальное состояние отладчика.
pollPairedMovieDebugStart = function() {
    var editor = desktopSVG[1];
    if (!debugStartSent && desktopReady && editor.frame && !editor.pending && !editor.queue.length) {
        var focused = _root.focusDesktopSVG(editor, false);
        var started = _root.dispatchDesktopChromeCommand(1, 64);
        debugStartSent = true;
    }
    var guest = editor.sceneMovie;
    var passed = false;
    if (guest) {
        if (debugStartWithoutSWD) {
            if (!debugStartResumed && guest.debugStop && !guest.debugLine) {
                trace("PASS Debug Start stopped at the first AVM1 action without SWD");
                var continued = _root.controlDesktopMovieDebug(editor, 2);
                debugStartResumed = true;
            }
            if (debugStartResumed && !guest.debugStop && guest.output &&
                guest.output.indexOf("DEBUG START FRAME") >= 0) {
                trace("PASS Debug Start ran the frame script without SWD");
                passed = true;
            }
        } else {
            if (guest.debugStop && guest.debugLine == 1) {
                trace("PASS Debug Start stopped in the frame source");
                passed = true;
            }
        }
    }
    if (!passed && getTimer() - debugStartTime < 20000) {
        var next = setTimeout(_root.pollPairedMovieDebugStart, 30);
    } else {
        if (!passed) {
            trace("FAIL Debug Start | " + editor.sceneNotice + " | stop " + guest.debugStop +
                " | line " + guest.debugLine + " | output " + guest.output);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};

debugStartTimer = setTimeout(_root.pollPairedMovieDebugStart, 30); // EN/RU: First probe / первый опрос.
