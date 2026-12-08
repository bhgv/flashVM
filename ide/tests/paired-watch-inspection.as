// Copyright (c) 2026 bhgv
// EN: Step the stock movie debugger through a real deletion and observed array fields.
// RU: Провести штатный отладчик ролика через настоящее удаление и просмотр элементов массива.

watchInspectionPhase = 0; // EN/RU: Last admitted test stage / последний подтверждённый этап.
watchInspectionStart = getTimer(); // EN/RU: Test deadline origin / начало отсчёта таймаута.


// EN: Check both the deleted field's own display and the surviving array element's card.
// RU: Проверить отдельную карточку удалённого поля и карточку сохранившегося элемента.
checkPairedWatchDeletion = function(watch) {
    var pin = watch.pinned[_root.desktopWatchPinIndex(watch, watch.testArray)];
    var rows = _root.desktopWatchDisplayRows(watch, pin);
    var at = 0;
    var row = false;
    while (at < rows.length && !row) {
        if (rows[at][1] == watch.testRemoved) {
            row = rows[at];
        }
        at = at + 1;
    }
    var pinned = watch.pinned[_root.desktopWatchPinIndex(watch, watch.testRemoved)];
    var own = _root.desktopWatchDisplayRows(watch, pinned);
    var value = _root.desktopWatchRowValue(watch, own[0]);
    return watch.mode == 2 && row.removed && own[0].removed && row[0][4] == "41" &&
        value.indexOf("Removed") == 0 && watch.changed[watch.testField] &&
        watch.paths[watch.testField][0][4] == "8";
};


// EN: Drive breakpoints and a final step using the live scene's ordinary debugger.
// RU: Поставить точки и выполнить последний шаг штатным отладчиком живой сцены.
pollPairedWatchInspection = function() {
    var editor = desktopSVG[1];
    var guest = editor.sceneMovie;
    var watch = editor.movieWatch;
    var draft = editor.movieSource;
    if (desktopReady && editor.frame && !editor.pending) {
        if (!watchInspectionPhase) {
            var page = _root.pressDesktopSVGScene(editor, 4);
            var started = _root.pressDesktopSVGScene(editor, 87);
            watchInspectionPhase = 1;
        }
        if (watchInspectionPhase == 1 && watch.ready && watch.line == 1) {
            var placed = _root.putDesktopMoviePoint(editor, guest.debugUnit, 6, true, false);
            watchInspectionPhase = 2;
        }
        if (watchInspectionPhase == 2 && guest.debugPointAck && !guest.debugPointStatus) {
            var continued = _root.controlDesktopMovieDebug(editor, 2);
            watchInspectionPhase = 3;
        }
        if (watchInspectionPhase == 3 && watch.ready && watch.line == 6 && draft.frame &&
            _root.checkPairedWatchSource(watch, draft)) {
            trace("PASS Watch resolved indexed source hits and rejected computed receivers");
            if (_root.checkPairedWatchFinder(watch, watch.window.pane)) {
                trace("PASS Watch searched by value and copied it from the card menu");
            }
            if (!editor.movieTimer) {
                trace("PASS stopped movie stopped polling the guest mailbox");
            }
            if (_root.checkPairedWatchRadix(watch, draft)) {
                trace("PASS Watch fitted and switched fractional decimal, hex and binary");
            }
            var pinned = _root.showDesktopWatchPin(watch, watch.testRemoved);
            var placed = _root.putDesktopMoviePoint(editor, guest.debugUnit, 9, true, false);
            watchInspectionPhase = 4;
        }
        if (watchInspectionPhase == 4 && guest.debugPointAck >= 2 && !guest.debugPointStatus) {
            var continued = _root.controlDesktopMovieDebug(editor, 2);
            watchInspectionPhase = 5;
        }
        if (watchInspectionPhase == 5 && watch.ready && watch.line == 9) {
            if (_root.checkPairedWatchDeletion(watch)) {
                trace("PASS Watch showed a deleted field and kept the changed sibling visible");
            }
            var stepped = _root.controlDesktopMovieDebug(editor, 4);
            watchInspectionPhase = 6;
        }
        if (watchInspectionPhase == 6 && watch.ready && watch.line == 10) {
            if (!watch.removed[watch.testRemoved] && _root.checkPairedWatchPartial()) {
                trace("PASS Watch retired the deleted row after the following stop");
            }
            var placed = _root.putDesktopMoviePoint(editor, guest.debugUnit, 14, true, false);
            watchInspectionPhase = 7;
        }
        var paged = _root.checkPairedWatchPaging(editor, watch, draft, guest);
    }
    if (watchInspectionPhase < 12 && getTimer() - watchInspectionStart < 26000) {
        var queued = setTimeout(_root.pollPairedWatchInspection, 40);
    } else {
        if (watchInspectionPhase != 12) {
            trace("FAIL Watch inspection phase " + watchInspectionPhase + " line " + watch.line +
                " pool " + watch.completeMask + " point " + guest.debugPointAck + " status " + editor.sceneNotice);
        }
        var closed = _root.stopDesktopSVGTest(editor);
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};
watchInspectionTimer = setTimeout(_root.pollPairedWatchInspection, 40);
