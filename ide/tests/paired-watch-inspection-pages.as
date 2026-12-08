// Copyright (c) 2026 bhgv
// EN: Verify pages and change highlighting at two real debugger stops.
// RU: Проверить страницы и подсветку изменений на двух реальных остановках.


// EN: Page the array in the live pane, then compare the tail at a second stop.
// RU: Дочитать массив в живой панели и сравнить его хвост на следующей остановке.
checkPairedWatchPaging = function(editor, watch, draft, guest) {
    if (watchInspectionPhase == 7 && guest.debugPointAck >= 3 && !guest.debugPointStatus) {
        var continued = _root.controlDesktopMovieDebug(editor, 2);
        watchInspectionPhase = 8;
    }
    if (watchInspectionPhase == 8 && watch.ready && watch.line == 14 && draft.frame) {
        watch.testRange = _root.pairedWatchSourcePath(watch, draft, "bins[63]", 1);
        if (watch.testRange && !watch.paths[watch.testRange + "/5b36335d"]) {
            watch.testPageStop = watch.serial;
            watchInspectionPhase = 9;
        }
    }
    if (watchInspectionPhase == 9) {
        var path = watch.testRange;
        var tail = watch.paths[path + "/5b36335d"];
        if (tail && tail[0][4] == "1063" && watch.serial == watch.testPageStop) {
            trace("PASS Watch paged an uncopied array field without advancing the stop");
            var placed = _root.putDesktopMoviePoint(editor, guest.debugUnit, 16, true, false);
            watchInspectionPhase = 10;
        } else {
            var row = [watch.paths[path][0], path, 0, true, true, false];
            var actions = _root.desktopWatchRowActions(watch, row);
            if (actions.join("|").indexOf("Read more fields") >= 0) {
                var paged = _root.applyDesktopWatchRowAction(watch, row, "Read more fields", watch.window.pane.watch);
            }
        }
    }
    if (watchInspectionPhase == 10 && guest.debugPointAck >= 4 && !guest.debugPointStatus) {
        var continued = _root.controlDesktopMovieDebug(editor, 2);
        watchInspectionPhase = 11;
    }
    if (watchInspectionPhase == 11 && watch.ready && watch.line == 16) {
        var path = watch.testRange + "/5b36335d";
        if (watch.paths[path][0][4] == "1064" && watch.changed[path]) {
            trace("PASS Watch re-read the field and highlighted its change at the next stop");
            watchInspectionPhase = 12;
        }
    }
};
