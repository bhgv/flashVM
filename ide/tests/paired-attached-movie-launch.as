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
    if (attachedTreePhase == 21 || attachedTreePhase == 22) {
        var frames = _root.attachedTreeFrameKeys(editor, watch.sourceGroup);
    }
    if (attachedTreePhase >= 13 && attachedTreePhase < 18) {
        var checked = _root.attachedTreeSourceKeys(watch.sourceGroup);
    }
    if (attachedTreePhase == 18 || getTimer() >= attachedTreeDeadline) {
        if (attachedTreePhase != 18) {
            trace("FAIL attached MovieClip phase " + attachedTreePhase + " / " + editor.movieDebugText +
                " / " + editor.remoteMeta + " / " + editor.sceneMovie.debugScene + " / " +
                watch.sourceGroup.active.path + " / stop " + attachedTreeStepStop +
                " / source focus " + desktopClipFocus.path + " / " + !!watch.sourceGroup.active.frame +
                " / controls " + desktopChromeCommands.length);
        }
        if (editor.movieWindow) {
            var closed = _root.closeDesktopFloatingNote(editor.movieWindow);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    } else {
        var timer = setTimeout(_root.pollAttachedMovieTree, 50);
    }
};
// EN: Open a labeled future clip frame and keep the selected instance on its current frame.
// RU: Открыть будущий кадр по метке, оставив выбранный экземпляр на текущем кадре.
attachedTreeFrameKeys = function(editor, group) {
    var tree = editor.movieClipTree;
    if (attachedTreePhase == 21 && tree.timeline && !tree.pending && tree.frameVisible.length >= 2 &&
        tree.frameVisible[1][4] == "other") {
        var note = editor.movieWindow;
        var shelf = note.pane.getInstanceAtDepth(32);
        var opened = _root.routeDesktopMovieClipTree(note, shelf._x + 30, shelf._y + 63, 0);
        attachedTreePhase = 22;
    }
    if (attachedTreePhase == 22 && group.active.path == "/alternate.as" && group.active.frame &&
        tree.byId["clip:" + tree.focus][2] == "1") {
        trace("PASS attached MovieClip opened a later frame without moving its playhead");
        var clips = _root.pressDesktopMovieClipNavigation(editor, tree, 100);
        var back = _root.pressDesktopMovieClipNavigation(editor, tree, 10);
        attachedTreePhase = 6;
    }
};


// EN: Toggle a confirmed source point twice and change files with the reader focused.
// RU: Дважды переключить подтверждённую точку и сменить файлы при фокусе в исходнике.
attachedTreeSourceKeys = function(group) {
    var active = group.active;
    if (attachedTreePhase == 13) {
        var tab = group.names["source:/authored.as"];
        if (tab) {
            var opened = _root.visitDesktopDebugTab(group, tab, 1, 0, true);
            attachedTreePhase = 14;
        }
    }
    if (attachedTreePhase == 14 && active.frame && active.path == "/authored.as" && active == desktopClipFocus) {
        if (_root.dispatchDesktopFocusedKey(1, 120, 1, "", false)) {
            attachedTreePhase = 15;
        }
    }
    var points = _root.desktopBreakpointLines("/authored.as");
    if (attachedTreePhase == 15 && points.l1 && _root.dispatchDesktopFocusedKey(1, 120, 1, "", false)) {
        attachedTreePhase = 16;
    }
    if (attachedTreePhase == 16 && !points.l1) {
        var code = 34;
        if (group.tabs[active.tab[0] - 1][2] == "/stage.as") {
            code = 33;
        }
        var switched = _root.dispatchDesktopFocusedKey(1, code, 1, "", true);
        if (switched && group.active.path == "/stage.as" && group.active == desktopClipFocus) {
            attachedTreePhase = 17;
        }
    }
    if (attachedTreePhase == 17 && active.frame && active.debugText.indexOf("sibling") >= 0) {
        trace("PASS attached source shortcuts toggled an acknowledged breakpoint and switched tabs");
        attachedTreePhase = 18;
    }
};


attachedTreeTimer = setTimeout(_root.pollAttachedMovieTree, 50); // Initial readiness probe.
