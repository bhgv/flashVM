// Copyright (c) 2026 bhgv
// EN: Observe actual SDL commands after the document and code workers acknowledge them.
// RU: Проверить настоящие команды SDL после подтверждения потоками документа и кода.

clipInputCode = true; // EN/RU: Require the code window / ожидать окно кода.
clipInputTargetPosted = false; // EN/RU: Copied library coordinates / координаты библиотеки переданы.
clipInputObserved = false; // EN/RU: Input sequence complete / последовательность ввода выполнена.
clipInputMovePosted = false; // EN/RU: Title target published / точка заголовка опубликована.
clipInputNativeDrag = false; // EN/RU: Capture observed before release / захват замечен до отпускания.
clipInputOrigin = false;     // EN/RU: Initial code window position / исходное положение окна кода.
clipInputStockGesture = onDesktopGesture; // EN/RU: Stock native input handler / штатный нативный ввод.


// EN: Observe the native capture on its own turn, including while transport is idle.
// RU: Проверить нативный захват в его собственном проходе, включая ожидание транспорта.
onDesktopGesture = function() {
    var handled = _root.clipInputStockGesture();
    var capture = desktopActiveDrag;
    if (!!capture.clipCode * !(hostInput.get("dragKey") - capture.key)) {
        clipInputNativeDrag = true;
    }
};


// EN: Give the fixture the library hit point or the final model result through VFS.
// RU: Передать тесту координаты библиотеки либо результат модели через VFS.
asinc function writeMovieClipInputResult(path, text) {
    var file = vfs.open(path, "wx");
    var bytes = [];
    var at = 0;
    while (Math.max(0, text.length - at)) {
        var added = bytes.push(text.charCodeAt(at));
        at = at + 1;
    }
    var written = file.write(bytes);
    var closed = file.close();
}


// EN: Let the normal desktop process input until both the placement and menu are acknowledged.
// RU: Обрабатывать штатный ввод рабочего стола до подтверждения размещения и команды меню.
onTerminalEvent = function() {
    var delay = _root.vectorAuthoringTerminal();
    var editor = desktopSVG[1];
    var draft = editor.clipDrafts[1];
    var entry = editor.frame[9][3][0];
    if (!!draft.frame * clipInputCode * !clipInputMovePosted) {
        clipInputMovePosted = true;
        clipInputOrigin = [draft.pane._x, draft.pane._y];
        var target = _root.writeMovieClipInputResult("clip-drag.txt",
            (draft.pane._x + 16) + " " + (draft.pane._y + 10) + "\n");
    }
    if (!!draft.frame * !!desktopActiveDrag.clipCode *
        !(hostInput.get("dragKey") - draft.pane._dragRasterKey)) {
        clipInputNativeDrag = true;
    }
    if (!!entry[3] * !clipInputCode * !clipInputTargetPosted * !(editor.sceneTab - 3)) {
        var row = editor.scenePalette.controls.getInstanceAtDepth(desktopSVGSceneLibraryID + entry[0]);
        if (row) {
            var point = [];
            point.x = 45;
            point.y = 10;
            var mapped = row.localToGlobal(point);
            var shared = _root.writeMovieClipInputResult("library-tap.txt",
                Math.round(point.x) + " " + Math.round(point.y) + "\n");
            clipInputTargetPosted = true;
        }
    }
    var placed = !clipInputCode * !(editor.frame[2].length - 4);
    var moved = clipInputNativeDrag * !(draft.pane._x - clipInputOrigin[0] - 80) *
        !(draft.pane._y - clipInputOrigin[1] - 48);
    if (!!entry[3] * !clipInputObserved * (clipInputCode * !!draft.frame * moved + placed)) {
        clipInputObserved = true;
        var proof = entry[1] + "|" + entry[3] + "|" + editor.frame[2].length + "|" + !!draft.frame;
        var file = _root.writeMovieClipInputResult("native-movieclip-ok.txt", proof);
        var finished = file.onDone(function(result) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        });
    }
    return delay;
};
