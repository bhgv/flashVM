// Copyright (c) 2026 bhgv
// EN: Exercise displayed Scene rows, the grid switch and saved library placement.
// RU: Проверить строки Scene, переключение сетки и сохранение размещения из библиотеки.

sceneListsStep = 0;                       // EN/RU: Last acknowledged step / подтверждённый этап.
sceneListsDeadline = getTimer() + 26000;  // EN/RU: End-to-end test bound / предел полной проверки.


// EN: Resolve a rendered control's centre through the production hit lookup and dispatch its ID.
// RU: Найти середину нарисованного элемента штатной проверкой попадания и передать его ID.
clickSceneListsControl = function(editor, id) {
    var clicked = false;
    var control = editor.scenePalette.controls.getInstanceAtDepth(id);
    if (control) {
        var point = [];
        point.x = control._hitWidth / 2;
        point.y = control._hitHeight / 2;
        var mapped = control.localToGlobal(point);
        if (_root.desktopSVGSceneHit(editor, point.x, point.y) == id) {
            var pressed = _root.pressDesktopSVGScene(editor, id);
            clicked = true;
        }
    }
    return clicked;
};


// EN: Verify row order and change a different layer's flags while Actor stays selected.
// RU: Проверить порядок строк и изменить другой слой, оставив Actor выбранным.
checkSceneLayerList = function(editor, step, view) {
    var panel = editor.scenePalette.controls;
    if (step == 0) {
        var back = panel.getInstanceAtDepth(30);
        var front = panel.getInstanceAtDepth(32);
        if (front._y < back._y && _root.clickSceneListsControl(editor, 31)) {
            sceneListsStep = 1;
        }
    }
    if (step == 1 && view[1] == 1 && !view[2][2][1]) {
        if (_root.clickSceneListsControl(editor, desktopSVGSceneVisibleID + 2)) {
            sceneListsStep = 2;
        }
    }
    if (step == 2 && view[1] == 1 && view[2][2][1]) {
        if (_root.clickSceneListsControl(editor, desktopSVGSceneLockID + 2)) {
            sceneListsStep = 3;
        }
    }
    if (step == 3 && view[1] == 1 && view[2][2][5]) {
        if (_root.clickSceneListsControl(editor, 2)) {
            trace("PASS Layers shows front-to-back rows and toggles the addressed layer");
            sceneListsStep = 4;
        }
    }
};


// EN: Scroll to frame nine, verify its annotations and change frame in the horizontal grid.
// RU: Прокрутить до девятого кадра, проверить его подписи и сменить кадр в горизонтальной сетке.
checkSceneFrameList = function(editor, step, view) {
    if (step == 4 && !editor.timelineGridMode && view[0] == 1 && view[1] == 1) {
        var clicked = _root.clickSceneListsControl(editor, desktopSVGSceneDownID);
        if (clicked && editor.sceneListTop[2] == 1) {
            sceneListsStep = 5;
        }
    }
    if (step == 5 && view[0] == 1) {
        var scripted = editor.scenePalette.controls.getInstanceAtDepth(109);
        if (scripted.listText3.text == "AS2" && scripted.listText4.text == "arrival" &&
            _root.clickSceneListsControl(editor, 109)) {
            sceneListsStep = 6;
        }
    }
    if (step == 6 && view[0] == 9 && view[1] == 1) {
        if (_root.clickSceneListsControl(editor, desktopSVGSceneLayoutID) && editor.timelineGridMode &&
            _root.clickSceneListsControl(editor, 386)) {
            sceneListsStep = 7;
        }
    }
    if (step == 7 && editor.timelineGridMode && view[0] == 10 && view[1] == 1) {
        if (_root.clickSceneListsControl(editor, desktopSVGSceneLayoutID) &&
            !editor.timelineGridMode && editor.scenePalette.controls.getInstanceAtDepth(110)) {
            trace("PASS Timeline list and Grid share frames, layers, labels and scripts");
            var inserted = _root.clickSceneListsControl(editor, 23);
            if (inserted) {
                sceneListsStep = 8;
            }
        }
    }
    if (step == 8 && _root.desktopSVGTimelineHasKey(view[2][1], 10) && _root.clickSceneListsControl(editor, 3)) {
        sceneListsStep = 9;
    }
};


// EN: Scroll the long library, select its MovieClip row and place the selected definition.
// RU: Прокрутить длинную библиотеку, выбрать строку MovieClip и разместить это определение.
checkSceneLibraryList = function(editor, step) {
    var id = desktopSVGSceneLibraryID + 12;
    var clip = editor.scenePalette.controls.getInstanceAtDepth(id);
    if (step == 9 && editor.sceneTab == 3 && !clip) {
        var scrolled = _root.clickSceneListsControl(editor, desktopSVGSceneDownID);
    }
    if (step == 9 && clip && editor.sceneListTop[3] > 0 && clip.listText2.text == "MovieClip") {
        if (_root.clickSceneListsControl(editor, id) && _root.selectedDesktopLibraryEntry(editor)[0] == 12) {
            var placed = _root.clickSceneListsControl(editor, 55);
            if (placed) {
                sceneListsStep = 10;
            }
        }
    }
    if (step == 10 && editor.librarySlot == 12) {
        var saved = _root.queueDesktopEditorKey(83, 1, true, true);
        sceneListsStep = 11;
    }
};


// EN: Advance the test only when the production document worker has replied.
// RU: Продолжать проверку только после ответа штатного потока документа.
pollPairedSceneLists = function() {
    var editor = desktopSVG[1];
    var step = sceneListsStep;
    if (desktopReady && editor.frame && editor.scenePalette.controls && !editor.pending && !editor.queue.length) {
        var view = editor.frame[9];
        if (step < 4) {
            var layers = _root.checkSceneLayerList(editor, step, view);
        }
        if (step >= 4 && step < 9) {
            var frames = _root.checkSceneFrameList(editor, step, view);
        }
        if (step >= 9 && step < 11) {
            var library = _root.checkSceneLibraryList(editor, step);
        }
        if (step == 11 && editor.base == editor.saved && editor.frame[6] == editor.synced) {
            trace("PASS Library scrolled to and placed the selected MovieClip");
            sceneListsStep = 12;
        }
    }
    if (sceneListsStep < 12 && getTimer() < sceneListsDeadline) {
        var next = setTimeout(_root.pollPairedSceneLists, 30);
    } else {
        if (sceneListsStep != 12) {
            trace("FAIL Scene list step " + sceneListsStep + " " + editor.sceneNotice);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};

sceneListsTimer = setTimeout(_root.pollPairedSceneLists, 30); // EN/RU: Start observer / запустить наблюдатель.
