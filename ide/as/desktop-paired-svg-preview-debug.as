// Copyright (c) 2026 bhgv
// EN: Display copied AVM1 stops and send controls to the independent debugger.
// RU: Показывать копии остановок AVM1 и передавать команды независимому отладчику.


// EN: Turn bounded debug rows into a readable location, stack and locals.
// RU: Показать по строкам снимка позицию, стек и локальные значения.
desktopSVGDebugText = function(snapshot) {
    var result = snapshot;
    if (!snapshot.indexOf("debug.state=stopped")) {
        var rows = snapshot.split("\n");
        var at = 0;
        var text = ["Paused"];
        while (Math.max(0, rows.length - at)) {
            var row = rows[at];
            if (!row.indexOf("debug.offset=")) {
                var added = text.push("Action offset " + row.substr(13));
            }
            if (!row.indexOf("debug.frame.")) {
                var added = text.push(row.substr(12));
            }
            if (!row.indexOf("debug.local.")) {
                var added = text.push("  " + row.substr(12));
            }
            at = at + 1;
        }
        result = text.join("\n");
    }
    return result;
};


// EN: Poll copied state from the guest without advancing its stopped activation.
// RU: Опросить копию состояния, не продвигая остановленный кадр вызова.
advanceDesktopSVGDebug = function(editor) {
    var guest = editor.sceneMovie;
    if (!!guest * !editor.closed) {
        if (guest.tick()) {
            var snapshot = guest.debugText;
            var old = editor.movieDebugText;
            if (!!snapshot.indexOf(old) + Math.abs(old.length - snapshot.length)) {
                editor.movieDebugText = snapshot;
                var status = _root.desktopSVGDebugText(snapshot);
                var drawn = _root.updateDesktopFloatingNote(editor.movieWindow, status);
            }
            editor.movieTimer = setTimeout(function() {
                editor.movieTimer = false;
                var next = _root.advanceDesktopSVGDebug(editor);
            }, 50);
        } else {
            var failed = _root.failDesktopSVGTest(editor, "Movie debugger stopped");
        }
    }
};


// EN: Lay out the movie debugger controls on its own movable window.
// RU: Разместить команды отладки в её отдельном перемещаемом окне.
paintDesktopSVGDebugButtons = function(pane, width) {
    var labels = ["Pause", "Continue", "Step", "Next"];
    var at = 0;
    while (Math.max(0, labels.length - at)) {
        var shown = _root.paintDesktopSVGSceneButton(pane, 10 + at, labels[at],
            [width - 249 + at * 48, 3, 47, 19], false);
        at = at + 1;
    }
};
