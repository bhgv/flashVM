// Copyright (c) 2026 bhgv
// EN: Check caret-only presentation and placement of a second live editor.
// RU: Проверить обновление только каретки и размещение второго живого редактора.

placementPhase = 0; // Driver phase / Этап сценария.
placementDeadline = getTimer() + 18000; // Fixture deadline / Срок сценария.
placementEditor = false; // First editor and the placement anchor / Первый редактор и ориентир.
placementRect = false; // Original first window bounds / Начальные границы первого окна.
placementText = "alpha beta gamma"; // Stable one-line viewport / Однострочный вид.
placementPaints = 0; // Full source paints during one selection move / Полные отрисовки при выборе.
var placementPaint = _root.paintDesktopEditor; // Original source presenter / Штатная отрисовка исходника.


// EN: Count complete repaints of the first editor while its view is stable.
// RU: Считать полные отрисовки первого редактора, пока его вид стабилен.
paintDesktopEditor = function(editor) {
    if ((placementPhase == 3 || placementPhase == 31) && editor == placementEditor) {
        placementPaints = placementPaints + 1;
    }
    var painted = _root.placementPaint(editor);
};


// EN: Type into a draft and move its caret left while retaining the original anchor.
// RU: Набрать текст черновика и сдвинуть каретку влево, сохранив опору выделения.
placementCaret = function(editor) {
    if (placementPhase == 0) {
        placementPhase = 1;
        var opened = desktopChromeCommands.push([1, 28, ""]);
    }
    if (placementPhase == 1 && editor.frame && !editor.pending) {
        placementEditor = editor;
        placementPhase = 2;
        var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, placementText], false);
    }
    if (placementPhase == 2 && editor.frame[2] == placementText && !editor.pending &&
        !editor.analysisTask && !editor.analysisTimer && !editor.symbolJob.task) {
        placementPhase = 3;
        var moved = _root.queueDesktopEditorJob(editor, ["key", 37, false, true, ""], false);
    }
    if (placementPhase == 3 && editor.frame[5][4] == placementText.length - 1 &&
        editor.frame[5][5] == placementText.length && placementPaints == 0) {
        placementPhase = 31;
        var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, "!"], false);
    }
    if (placementPhase == 31 && editor.frame[2] == "alpha beta gamm!" &&
        editor.pane.body.text == editor.frame[2] && placementPaints == 0) {
        placementRect = _root.desktopWindowRect(editor.pane, desktopFront.windows.floatingCode);
        placementPhase = 4;
        var opened = desktopChromeCommands.push([1, 28, ""]);
    }
};


// EN: Verify that the new window does not cover the original editor or move it.
// RU: Проверить, что новое окно не перекрывает первый редактор и не сдвигает его.
placementSeparated = function(editor) {
    var layer = desktopFront.windows.floatingCode;
    var first = _root.desktopWindowRect(placementEditor.pane, layer);
    var added = _root.desktopWindowRect(editor.pane, layer);
    var cover = 1;
    if (first && added) {
        cover = _root.desktopWindowCover([first], added[0], added[1], added[2] - added[0], added[3] - added[1]);
    }
    return first && added && !cover && first[0] == placementRect[0] && first[1] == placementRect[1];
};


// EN: Observe the committed scene and shut it down through the normal desktop command.
// RU: Проверить опубликованный рабочий стол и закрыть его штатной командой.
pollEditorPlacement = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        var moved = _root.placementCaret(editor);
        var complete = placementPhase == 4 && editor != placementEditor && editor.frame &&
            _root.placementSeparated(editor);
        if (complete || getTimer() > placementDeadline) {
            if (complete) {
                trace("PASS paired caret move reused the source paint and the new editor avoided the active pane");
            } else {
                trace("FAIL editor placement phase " + placementPhase + " / full paints " + placementPaints);
            }
            placementPhase = 5;
            var quit = desktopChromeCommands.push([1, 7, ""]);
        }
    }
    if (placementPhase != 5) {
        var timer = setTimeout(_root.pollEditorPlacement, 45);
    }
};

var placementTimer = setTimeout(_root.pollEditorPlacement, 45); // First desktop poll / Первый опрос.
