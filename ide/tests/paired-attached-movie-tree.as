// Copyright (c) 2026 bhgv
// EN: Drive the attached debugger tree against a separate FlashVM.
// RU: Проверить дерево подключённого отладчика на отдельной FlashVM.

attachedTreeStepStop = 0; // Stop token before the last toolbar command.
attachedTreePhase = 0; // Current expected observation.
attachedTreeDeadline = getTimer() + 30000; // Total mounted-session deadline in milliseconds.


// EN: Return a named live clip from the copied native hierarchy.
// RU: Вернуть именованный клип из копии нативной иерархии.
attachedTreeRow = function(tree, name) {
    var row = false;
    var at = 0;
    while (tree && at < tree.rows.length && !row) {
        if (tree.rows[at][8] == name) {
            row = tree.rows[at];
        }
        at = at + 1;
    }
    return row;
};


// EN: Press the row from its painted position, optionally twice within the double-click interval.
// RU: Нажать на нарисованную строку один или два раза за интервал двойного щелчка.
attachedTreeTap = function(editor, id, twice) {
    var tree = editor.movieClipTree;
    var note = editor.movieWindow;
    var shelf = note.pane.getInstanceAtDepth(32);
    var at = 0;
    while (at < tree.visible.length && tree.visible[at][0][0] != id) {
        at = at + 1;
    }
    if (at < tree.visible.length) {
        var x = shelf._x + 80;
        var y = shelf._y + 27 + 32 * at;
        var tapped = _root.routeDesktopMovieClipTree(note, x, y, 0);
        if (twice) {
            var opened = _root.routeDesktopMovieClipTree(note, x, y, 0);
        }
    }
};


// EN: Resolve a rendered toolbar button to the command receiver through its hit depth.
// RU: Направить нажатие нарисованной кнопки через глубину попадания.
attachedTreeToolbar = function(editor, depth) {
    var note = editor.movieWindow;
    var button = note.pane.getInstanceAtDepth(depth);
    var point = [];
    point.x = 5;
    point.y = 5;
    var world = button.localToGlobal(point);
    var hit = note.pane.getChildDepthAtPoint(point.x, point.y);
    var handled = _root.handleDesktopMovieNoteCommand(note, hit);
    return handled && hit == depth;
};


// EN: Verify the frame next to the tree, source tab, history and paused hit test.
// RU: Проверить кадр рядом с деревом, вкладку исходника, историю и выбор на паузе.
attachedTreeBrowse = function(editor, tree) {
    var guest = editor.sceneMovie;
    var nested = _root.attachedTreeRow(tree, "nested");
    var parent = _root.attachedTreeRow(tree, "authored");
    if (attachedTreePhase == 2 && nested && parent && guest.image && nested[1] == parent[0] && guest.image.getPixel(15, 15) == 16711680) {
        if (_root.attachedTreeToolbar(editor, 10)) {
            attachedTreePhase = 3;
        }
    }
    if (attachedTreePhase == 3 && guest.debugStop && nested) {
        var tapped = _root.attachedTreeTap(editor, nested[0], false);
        attachedTreePhase = 4;
    }
    if (attachedTreePhase == 4 && tree.selected == nested[0] && tree.box[0] == 10 && tree.box[2] == 10) {
        trace("PASS attached MovieClip tree outlined the nested clip");
        var opened = _root.attachedTreeTap(editor, parent[0], true);
        attachedTreePhase = 5;
    }
    var active = desktopWatch.sourceGroup.active;
    if (attachedTreePhase == 5 && tree.focus == parent[0] &&
        active.path.indexOf("authored.as") >= 0 && active.debugText.indexOf("createEmptyMovieClip") >= 0 &&
        guest.image.getPixel(70, 15) == 16777215) {
        trace("PASS attached MovieClip focused its own frame and opened its SWD source");
        var back = _root.pressDesktopMovieClipNavigation(editor, tree, 10);
        attachedTreePhase = 6;
    }
    if (attachedTreePhase == 6 && tree.focus == 0 && !tree.pending) {
        var forward = _root.pressDesktopMovieClipNavigation(editor, tree, 32);
        attachedTreePhase = 7;
    }
    if (attachedTreePhase == 7 && tree.focus == parent[0] && !tree.pending) {
        trace("PASS attached MovieClip traversed its back and forward history");
        var back = _root.pressDesktopMovieClipNavigation(editor, tree, 10);
        attachedTreePhase = 8;
    }
    if (attachedTreePhase == 8 && tree.focus == 0 && !tree.pending) {
        var film = editor.movieWindow.pane.getInstanceAtDepth(6);
        var point = [];
        point.x = 15;
        point.y = 15;
        var world = film.localToGlobal(point);
        var first = _root.routeDesktopFloatingNoteBody(editor.movieWindow, point.x, point.y, 2, 1);
        var again = _root.routeDesktopFloatingNoteBody(editor.movieWindow, point.x, point.y, 2, 1);
        attachedTreePhase = 9;
    }
    if (attachedTreePhase == 9 && tree.focus == nested[0] && guest.debugStop &&
        guest.image.getPixel(50, 30) == 16711680) {
        trace("PASS attached MovieClip picked deepest paint by double-click without resuming");
        attachedTreeStepStop = guest.debugStop;
        if (_root.attachedTreeToolbar(editor, 12)) {
            attachedTreePhase = 10;
        }
    }
    if (attachedTreePhase == 10 && guest.debugStop > attachedTreeStepStop && tree.focus == nested[0]) {
        attachedTreeStepStop = guest.debugStop;
        if (_root.attachedTreeToolbar(editor, 13)) {
            attachedTreePhase = 11;
        }
    }
    if (attachedTreePhase == 11 && guest.debugStop > attachedTreeStepStop && tree.focus == nested[0] &&
        _root.attachedTreeToolbar(editor, 11)) {
        attachedTreePhase = 12;
    }
    if (attachedTreePhase == 12 && !guest.debugStop && tree.focus == nested[0]) {
        trace("PASS attached MovieClip toolbar paused, stepped and resumed without losing focus");
        attachedTreePhase = 13;
    }
};


// EN: Attach through the normal palette and open Clips from its real Watch button.
// RU: Подключиться штатной палитрой и открыть Clips настоящей кнопкой Watch.
pollAttachedMovieTree = function() {
    var watch = desktopWatch;
    if (desktopReady && attachedTreePhase == 0) {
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
