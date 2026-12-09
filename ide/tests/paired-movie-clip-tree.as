// Copyright (c) 2026 bhgv
// EN: Exercise the normal Debug Movie window and loaded sources in Dis IDE.
// RU: Проверить штатное окно Debug Movie и загруженные исходники в Dis IDE.

treeTestPoint = false; // EN/RU: Set the external line point once / установить точку внешнего файла один раз.
treeTestPhase = 0; // EN/RU: Last completed action / выполненный этап.
treeTestDeadline = getTimer() + 35000; // EN/RU: Timeout in ms / ограничение времени в мс.


// EN: Locate one live named clip in the editor model.
// RU: Найти живой клип по имени в модели редактора.
pairedTreeClip = function(tree, name) {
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


// EN: Click the actual visible row, optionally twice within the input double-click interval.
// RU: Щёлкнуть по видимой строке, при запросе дважды в интервале двойного щелчка.
pairedTreeClick = function(note, tree, id, doubleClick) {
    var at = 0;
    while (at < tree.visible.length && tree.visible[at][0][0] != id) {
        at = at + 1;
    }
    var sent = at < tree.visible.length;
    if (sent) {
        var shelf = note.pane.getInstanceAtDepth(32);
        var y = shelf._y + shelf.rowsTop + 6 + 32 * at;
        var first = _root.routeDesktopMovieClipTree(note, shelf._x + 80, y, 0);
        if (doubleClick) {
            var second = _root.routeDesktopMovieClipTree(note, shelf._x + 80, y, 0);
        }
    }
    return sent;
};


// EN: Exercise source lookup, outline, history arrows and paused canvas hit testing.
// RU: Проверить исходник, рамку, историю переходов и попадание в кадр на остановке.
pairedTreeBrowse = function(editor, guest, tree) {
    var note = editor.movieWindow;
    var parent = _root.pairedTreeClip(tree, "authored");
    var external = _root.pairedTreeClip(tree, "external");
    var nested = _root.pairedTreeClip(tree, "nested");
    var missing = _root.pairedTreeClip(tree, "missing");
    var discard = _root.pairedTreeClip(tree, "discard");
    var output = guest.output;
    var start = output.indexOf("loader-start");
    var progress = output.indexOf("loader-progress");
    var complete = output.indexOf("loader-complete");
    var init = output.indexOf("loader-init");
    var loaded = !missing || (start >= 0 && progress > start && complete > progress && init > complete &&
        output.indexOf("loader-error:URLNotFound") >= 0 && output.indexOf("loader-unload-queued") >= 0 && discard[7] == "Created");
    if (treeTestPhase == 2 && loaded && external[7] == "Loaded" && parent[1] == external[0] &&
        nested[1] == parent[0] && guest.image.getPixel(210, 110) != 16777215) {
        var requested = _root.controlDesktopMovieDebug(editor, 1);
        treeTestPhase = 3;
    }
    if (treeTestPhase == 3 && guest.debugStop && _root.pairedTreeClick(note, tree, nested[0], false)) {
        treeTestPhase = 4;
    }
    if (treeTestPhase == 4 && tree.selected == nested[0] && tree.box[0] == 195 && tree.box[2] == 30) {
        trace("PASS loaded MovieClip ancestry and the selected instance outline");
        var sent = _root.pairedTreeClick(note, tree, parent[0], true);
        if (sent) {
            treeTestPhase = 5;
        }
    }
    var active = editor.movieSourceGroup.active;
    if (treeTestPhase == 5 && tree.focus == parent[0] && active.path.indexOf("authored.as") >= 0 &&
        active.debugText.indexOf("createEmptyMovieClip") >= 0 && active.debugUnit != 1) {
        if (!treeTestPoint) {
            treeTestPoint = _root.putDesktopMoviePoint(editor, active.debugUnit, 1, true, false);
        } else {
            if (guest.debugPointAck && guest.debugPointStatus == 0) {
                trace("PASS double-click opened the loaded MovieClip's exact SWD source");
                trace("PASS VM accepted a breakpoint in the loaded MovieClip script");
                var back = _root.pressDesktopMovieClipNavigation(editor, tree, 10);
                treeTestPhase = 6;
            }
        }
    }
    if (treeTestPhase == 6 && tree.focus == 0 && !tree.pending) {
        var forward = _root.pressDesktopMovieClipNavigation(editor, tree, 31);
        treeTestPhase = 7;
    }
    if (treeTestPhase == 7 && tree.focus == parent[0] && !tree.pending) {
        trace("PASS previous and next MovieClip visits");
        var back = _root.pressDesktopMovieClipNavigation(editor, tree, 10);
        treeTestPhase = 8;
    }
    if (treeTestPhase == 8 && tree.focus == 0 && !tree.pending) {
        var film = note.pane.getInstanceAtDepth(6);
        var point = [];
        point.x = 210;
        point.y = 110;
        var desktop = film.localToGlobal(point);
        var tap = _root.routeDesktopFloatingNoteBody(note, point.x, point.y, 2, 1);
        var doubleTap = _root.routeDesktopFloatingNoteBody(note, point.x, point.y, 2, 1);
        treeTestPhase = 9;
    }
    if (treeTestPhase == 9 && tree.focus == nested[0] && guest.debugStop &&
        tree.box[0] == 0 && tree.box[1] == 50 && tree.box[2] == 10 && tree.box[3] == 20) {
        trace("PASS paused frame picked the deepest painted MovieClip");
        var pixel = guest.image.getPixel(5, 60);
        var green = (pixel >> 8) & 255;
        if (green >= 125 && green <= 130 && guest.image.getPixel(210, 110) == 16777215) {
            trace("PASS focused MovieClip keeps its own pose and alpha");
            treeTestPhase = 10;
        }
    }
};


// EN: Launch through the scene controls, then wait for the real AS and native mailboxes.
// RU: Запустить команды сцены и дождаться штатных очередей AS и VM.
pollPairedMovieTree = function() {
    var editor = desktopSVG[1];
    if (treeTestPhase == 0 && desktopReady && editor && editor.frame && !editor.pending) {
        var tab = _root.pressDesktopSVGScene(editor, 4);
        if (editor.scenePalette.controls.getInstanceAtDepth(87)) {
            var launched = _root.pressDesktopSVGScene(editor, 87);
            treeTestPhase = 1;
        }
    }
    var guest = editor.sceneMovie;
    if (treeTestPhase == 1 && guest.debugStop) {
        var resumed = _root.controlDesktopMovieDebug(editor, 2);
        treeTestPhase = 2;
    }
    if (treeTestPhase >= 2 && treeTestPhase < 10 && editor.movieClipTree) {
        var checked = _root.pairedTreeBrowse(editor, guest, editor.movieClipTree);
    }
    if (treeTestPhase == 10 || getTimer() > treeTestDeadline) {
        if (treeTestPhase != 10) {
            trace("FAIL MovieClip tree stage " + treeTestPhase + " / " + guest.assetTicket +
                " / " + guest.assetPath + " / " + guest.debugSceneAck + " / " +
                editor.movieClipTree.pending + " / " + editor.movieSourceGroup.active.path +
                " / " + guest.debugScene + " / " + guest.output);
        }
        var closed = _root.stopDesktopSVGTest(editor);
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    } else {
        var scheduled = setTimeout(_root.pollPairedMovieTree, 40);
    }
};

treeTestTimer = setTimeout(_root.pollPairedMovieTree, 40); // EN/RU: Initial check / первый опрос.
