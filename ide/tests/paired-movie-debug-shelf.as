// Copyright (c) 2026 bhgv
// EN: Drive the shelf debugger with an open MovieClip draft.
// RU: Проверить запуск с полки при открытом черновике MovieClip.

sessionText = "this._rotation += 2;\n\ntrace(\"DEBUG TURN \" + Math.round(this._rotation));\nthis.gotoAndPlay(1);"; // EN/RU: Unaccepted script / черновик.


// EN: Check and activate a card at its displayed coordinates.
// RU: Проверить и активировать карточку по показанным координатам.
pressDebugSessionMirror = function(button, activate) {
    var point = [];
    point.x = 5;
    point.y = 5;
    var mapped = button.localToGlobal(point);
    var owner = _root.desktopDebugMirrorAt(point.x, point.y);
    if (owner && activate) {
        var pressed = _root.beginDesktopChrome(2, 1, true, point.x, point.y, 0);
    }
    return !!owner;
};


// EN: Require each debugger window to have a live button and a visible map rectangle.
// RU: Проверить живую кнопку и видимый прямоугольник карты для каждого окна отладки.
debugSessionMirrors = function(editor) {
    var shelf = desktopFront.getInstanceAtDepth(3).debugWindows;
    var owners = [editor.movieWindow, editor.movieWatch.window, editor.movieNote, editor.movieSource];
    var found = 0;
    var map = false;
    var source = false;
    var at = 0;
    while (at < shelf.entries.length) {
        var pair = shelf.entries[at];
        var owner = pair[0]._debugMirrorOwner;
        if (pair[0]._visible && pair[1]._visible && (owner == owners[0] || owner == owners[1] ||
            owner == owners[2] || owner == owners[3])) {
            found = found + 1;
            if (owner == owners[3]) {
                source = pair[0];
            }
            if (!map && _root.pressDebugSessionMirror(pair[1], false)) {
                map = pair[1];
            }
        }
        at = at + 1;
    }
    var selected = false;
    if (found == 4 && map && source) {
        var jumped = _root.pressDebugSessionMirror(map, true);
        var pressed = _root.pressDebugSessionMirror(source, true);
        selected = jumped && pressed && desktopClipFocus == editor.movieSource;
    }
    return selected;
};


// EN: Start the debugger through the shelf while input to the MovieClip draft is queued.
// RU: Запустить отладку с полки, пока ввод в черновик MovieClip стоит в очереди.
startPairedMovieDebugSession = function(editor, step) {
    if (step == 0 && desktopReady && editor.frame && !editor.pending && !editor.queue.length) {
        sessionStep = 0 - 1;
        var opened = _root.openDesktopClipSource(editor, 1);
    }
    var draft = editor.clipDrafts[1];
    if (step < 0 && draft.frame && !draft.pending) {
        var typed = _root.queueDesktopEditorJob(draft, ["key", 0, false, false, sessionText], false);
        sessionStep = 1;
        var focused = _root.focusDesktopSVG(editor, false);
        var started = _root.dispatchDesktopChromeCommand(1, 64);
    }
    if (step == 1 && editor.sceneMovie.debugLine == 1 && editor.movieSource.frame && editor.movieWatch.window &&
        editor.movieNote && editor.movieSource.debugText == sessionText && !draft.original &&
        _root.dirtyDesktopClipDraft(draft)) {
        if (_root.debugSessionMirrors(editor)) {
            var changed = _root.debugSessionSelectMovie(editor);
        }
    }
};
