// Copyright (c) 2026 bhgv
// EN: Attach the stock debugger, drive its preview checks and close the test session.
// RU: Подключить штатный отладчик, проверить предпросмотр и завершить сеанс.


// EN: Attach through the normal palette and open Clips from its real Watch button.
// RU: Подключиться штатной палитрой и открыть Clips настоящей кнопкой Watch.
pollAttachedMovieTree = function() {
    var watch = desktopWatch;
    if (desktopReady && attachedTreePhase == 0) {
        if (desktopWelcome) {
            var dismissed = _root.dismissDesktopWelcome();
        }
        var attach = desktopChromeCommands.push([1, 37, ""]);
        var panels = desktopChromeCommands.push([1, 50, ""]);
        attachedTreePhase = 1;
    }
    if (attachedTreePhase == 1 && watch.sourceGroup.tabs.length) {
        var pane = _root.desktopRootWindow(watch.slot);
        var button = false;
        if (pane.watch.stateBar) {
            button = pane.watch.stateBar.getInstanceAtDepth(3);
        }
        if (button) {
            var point = [];
            point.x = 5;
            point.y = 5;
            var world = button.localToGlobal(point);
            var click = _root.desktopWatchClick(watch, pane, point.x, point.y);
            if (desktopAttachedMovie && _root.attachedTreeToolbar(desktopAttachedMovie, 11)) {
                attachedTreePhase = 2;
            }
        }
    }
    var editor = desktopAttachedMovie;
    if (attachedTreePhase >= 2 && attachedTreePhase < 13 && editor.movieClipTree) {
        var checked = _root.attachedTreeBrowse(editor, editor.movieClipTree);
    }
    if (attachedTreePhase == 13 || getTimer() >= attachedTreeDeadline) {
        if (attachedTreePhase != 13) {
            trace("FAIL attached MovieClip phase " + attachedTreePhase + " / " + editor.movieDebugText +
                " / " + editor.remoteMeta + " / " + editor.sceneMovie.debugScene + " / " +
                watch.sourceGroup.active.path);
        }
        if (editor.movieWindow) {
            var closed = _root.closeDesktopFloatingNote(editor.movieWindow);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    } else {
        var timer = setTimeout(_root.pollAttachedMovieTree, 50);
    }
};
attachedTreeTimer = setTimeout(_root.pollAttachedMovieTree, 50); // Initial readiness probe.
