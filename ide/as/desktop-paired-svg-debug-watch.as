// Copyright (c) 2026 bhgv
// EN: Sample the local movie's stopped values into its independent Watch window.
// RU: Снимать значения остановленного ролика в отдельном окне Watch.


// EN: Open the Watch belonging to this movie, without taking over an external target.
// RU: Открыть Watch данного ролика, не перехватывая внешнюю сессию.
openDesktopMovieWatch = function(editor) {
    var watch = editor.movieWatch;
    if (!watch) {
        watch = [];
        watch.localEditor = editor;
        watch.open = [];
        watch.mode = 0;
        watch.top = 0;
        watch.tasks = editor.movieTasks || [];
        watch.taskId = editor.movieTask;
        editor.movieWatch = watch;
    }
    var text = "Pause the movie to inspect its variables.";
    watch.window = _root.openDesktopFloatingNote(watch.window, "Movie Watch", text,
        Math.max(90, desktopFrontWidth - 465), 152, false);
    if (!watch.window.debugWatch) {
        watch.window.debugWatch = watch;
        watch.window.width = 404;
        watch.window.height = 305;
        var bound = _root.bindDesktopFloatingNote(watch.window, desktopFrontWidth, desktopFrontHeight);
    }
    var shown = _root.presentDesktopEditor(watch.window.pane, true);
};


// EN: Decode the common copied stop rows into the local Watch tree and stack.
// RU: Разобрать общие строки остановки для локального дерева Watch и стека.
updateDesktopMovieWatch = function(editor, snapshot) {
    var watch = editor.movieWatch;
    watch.tasks = editor.movieTasks;
    var selected = _root.selectDesktopWatchSample(watch, editor.movieTask, watch.tasks);
    watch.ready = snapshot.indexOf("debug.state=stopped") == 0;
    watch.menu = false;
    var stop = "";
    if (watch.ready && editor.sceneMovie.watchPage) {
        stop = "" + editor.sceneMovie.debugStop;
    }
    if (watch.pageGuest != editor.sceneMovie) {
        watch.pageGuest = editor.sceneMovie;
        watch.stopToken = "";
    }
    var same = _root.beginDesktopWatchPages(watch, stop);
    if (desktopDebugCondition.valueWatch == watch && desktopDebugCondition.stop != editor.sceneMovie.debugStop) {
        var edit = _root.clearDesktopDebugCondition();
    }
    if (desktopDebugTip && desktopDebugTip.editor.debugSource && !desktopDebugTip.editor.debugGroup.remote &&
        desktopDebugTip.editor.editor.slot == editor.slot) {
        var tip = _root.clearDesktopDebugTip();
    }
    if (desktopDebugSourceMenu && desktopDebugSourceMenu.editor.debugSource && !desktopDebugSourceMenu.editor.debugGroup.remote &&
        desktopDebugSourceMenu.editor.editor.slot == editor.slot) {
        var menu = _root.clearDesktopDebugSourceMenu();
    }
    if (watch.ready && !same) {
        var copied = _root.copyDesktopMovieWatch(editor, snapshot, watch);
        var refreshed = _root.refreshDesktopWatchPages(watch, true);
    }
    var window = watch.window;
    if (window && !window.closed) {
        var drawn = _root.paintDesktopWatchPane(watch, window.pane, window.pane.details, watch.tasks);
        var shown = _root.presentDesktopEditor(window.pane, true);
    }
};


// EN: Replace the last stopped graph without changing the saved pins.
// RU: Заменить граф остановки, сохранив закрепления.
copyDesktopMovieWatch = function(editor, snapshot, watch) {
    watch.unit = editor.sceneMovie.debugUnit;
    watch.partial = snapshot.indexOf("debug.watch.partial=1") >= 0;
    watch.avm1 = true;
    watch.focus = "";
    if (watch.mode != 2) {
        watch.selected = "";
    }
    watch.symbol = "";
    watch.sceneSymbol = false;
    watch.sourceNote = "";
    watch.path = "";
    watch.line = editor.sceneMovie.debugLine;
    watch.functionName = "";
    watch.stack = [];
    var values = [];
    var lines = snapshot.split("\n");
    var at = 0;
    while (watch.ready && at < lines.length) {
        var row = lines[at];
        if (row.indexOf("debug.watch=") == 0) {
            var added = values.push(row.substr(12));
        }
        if (row.indexOf("debug.watch.complete=") == 0) {
            var added = values.push("!" + row.substr(21));
        }
        if (row.indexOf("debug.frame.") == 0) {
            var frame = row.substr(row.indexOf("=") + 1).split(" ");
            var engine = ["interpreter", "JIT", "native"][frame[1]];
            var caption = frame.slice(2).join(" ");
            var added = watch.stack.push([[false, "-", engine, caption, "action " + frame[0]], "", 0]);
        }
        if (row.indexOf("debug.source.hex=") == 0) {
            watch.path = _root.desktopWatchText(row.substr(17), 512);
        }
        if (row.indexOf("debug.function.hex=") == 0) {
            watch.functionName = _root.desktopWatchText(row.substr(19), 256);
        }
        at = at + 1;
    }
    var indexed = _root.desktopWatchIndex(watch, values.join(";"));
    var sampled = _root.sampleDesktopWatch(watch);
};
