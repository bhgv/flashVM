// Copyright (c) 2026 bhgv
// EN: Retain the paused AS3 view through an Apply rebuild.
// RU: Сохранять вид остановки AS3 при пересборке после Apply.

// EN: Reject a broken draft, then apply a new line and check the same debugger view.
// RU: Отклонить ошибочную правку, затем принять новую строку и проверить прежний вид отладки.
verifyAS3DesktopApply = function(movie, guest) {
    var draft = as3ApplyDraft;
    if (as3DesktopPhase == 20 && draft.frame && !draft.pending) {
        as3DesktopPhase = 21;
        var broken = _root.replaceAs3DesktopLibrary("value +", draft, true);
        var applied = _root.pressDesktopClipButton(draft, 1);
    }
    if (as3DesktopPhase == 21 && !draft.applying && movie.movieDebugDirty) {
        as3DesktopPhase = 22;
        var rebuilt = _root.controlDesktopMovieDebug(movie, 2);
    }
    if (as3DesktopPhase == 22 && !movie.movieRestart && movie.sceneNotice.indexOf(as3DesktopLibrary + ":4:") == 0 &&
        guest == as3ApplyGuest && guest.debugStop && guest.debugLine == 4 && movie.movieWatch == as3ApplyWatch) {
        trace("PASS AS3 refused rebuild kept the paused guest");
        as3DesktopPhase = 23;
        var fixed = _root.replaceAs3DesktopLibrary("value + 70", draft, true);
        var applied = _root.pressDesktopClipButton(draft, 1);
    }
    if (as3DesktopPhase == 23 && !draft.applying && movie.movieDebugDirty) {
        as3DesktopPhase = 24;
        var rebuilt = _root.controlDesktopMovieDebug(movie, 2);
    }
    var reader = as3ApplyGroup.active;
    var point = movie.moviePoints[0];
    if (as3DesktopPhase == 24 && guest != as3ApplyGuest && guest.debugStop && guest.debugLine == 5 &&
        reader.path == as3DesktopLibrary && reader.debugText.indexOf("value + 70") >= 0 &&
        movie.movieSourceGroup == as3ApplyGroup && as3ApplyGroup.tabs.length == 2 &&
        movie.movieWatch == as3ApplyWatch && as3ApplyWatch.pinned.length == 1 && point[1] == 5 && point[3]) {
        trace("PASS AS3 Apply rebuilt at the relocated point with Watch and source tabs");
        as3DesktopPhase = 25;
        var worker = _root.putDesktopMoviePoint(movie, 1, 10, true, false);
        var resumed = _root.controlDesktopMovieDebug(movie, 2);
    }
    if (as3DesktopPhase == 25 && (movie.movieTask * 1) > 0 && guest.debugStop &&
        guest.debugUnit == 1 && guest.debugLine == 10 && guest.debugText.indexOf("sample number 17") >= 0 &&
        movie.movieSourceGroup.active.path == as3DesktopEntry) {
        trace("PASS AS3 task kept its mapped source, local value and independent stop");
        as3DesktopPhase = 26;
        var resumed = _root.controlDesktopMovieDebug(movie, 2);
    }
    if (as3DesktopPhase == 26 && guest.debugText == "Task finished" && movie.movieOutput.indexOf("72") >= 0) {
        as3DesktopPhase = 11;
        var opened = desktopChromeCommands.push([7, 0, "/Project.swlp"]);
    }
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


// EN: Follow a local source stop and keep the same session through its later changes.
// RU: Следовать за остановкой и сохранить тот же сеанс после правок.
observeAS3DesktopDebug = function() {
    var movie = desktopProgramMovie;
    var guest = movie.sceneMovie;
    if (as3DesktopPhase == 10 && movie.sceneDebug && guest.debugStop && guest.debugLine) {
        if (movie.movieSourcePaths[guest.debugUnit] == as3DesktopLibrary && guest.debugLine == 4) {
            var reader = movie.movieSourceGroup.active;
            if (reader.frame && reader.debugText.indexOf("value + 40") >= 0 && movie.movieWatch.ready &&
                _root.showDesktopWatchPin(movie.movieWatch, "f0/76616c7565")) {
                trace("PASS AS3 Debug stepped into the unsaved linked source");
                as3DesktopPhase = 20;
                as3ApplyGuest = guest;
                as3ApplyWatch = movie.movieWatch;
                as3ApplyGroup = movie.movieSourceGroup;
                var point = _root.putDesktopMoviePoint(movie, guest.debugUnit, guest.debugLine, true, false);
                var draft = _root.openDesktopDebugSourceEditor(reader, guest.debugLine);
                as3ApplyDraft = reader.tab.edit;
            }
        } else {
            var next = _root.controlDesktopMovieDebug(movie, 3);
        }
    }
    if (as3DesktopPhase >= 20) {
        var applied = _root.verifyAS3DesktopApply(movie, guest);
    }
};


// EN: Report the actual stopped location and point when a replacement fails its checks.
// RU: При сбое проверки замены показать фактическое место остановки и точку.
reportAS3DesktopApply = function(movie) {
    var guest = movie.sceneMovie;
    trace("stop " + guest.debugUnit + ":" + guest.debugLine + " " + guest.debugStop + " task " + movie.movieTask);
    trace("points " + movie.moviePoints + " pins " + movie.movieWatch.pinned.length);
    trace("source " + movie.movieSourceGroup.active.path + " output " + movie.movieOutput);
};
