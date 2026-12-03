// Copyright (c) 2026 bhgv
// EN: Edit, save, reopen and run frame code through the paired IDE.
// RU: Редактировать, сохранять, открывать и исполнять код кадров в парной IDE.

frameTestTerminal = onTerminalEvent; // EN/RU: Production dispatcher / штатный обработчик.
frameTestStep = 0;                    // EN/RU: Current acknowledged step / подтверждённый шаг.
frameTestReopen = false;              // EN/RU: Source came from a project / исходники из проекта.


// EN: Submit text through the same field used for native paste and Enter.
// RU: Ввести текст через поле, обслуживающее обычную вставку и Enter.
function frameTestPath(editor, code, name) {
    var opened = _root.pressDesktopSVGScene(editor, code);
    var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, name, false);
    var entered = _root.handleDesktopSVGIdKey(editor, 1, 13, 1, "", false);
}


// EN: Hit the painted Label control and open the ordinary text entry.
// RU: Попасть по нарисованной кнопке Label и открыть штатное поле ввода.
function frameTestOpenLabel(editor) {
    var timeline = _root.pressDesktopSVGScene(editor, 2);
    var control = editor.pane.getInstanceAtDepth(15).getInstanceAtDepth(28);
    var point = [];
    point.x = 5;
    point.y = 7;
    var placed = control.localToGlobal(point);
    var code = _root.desktopSVGSceneHit(editor, point.x, point.y);
    if (!(code - 28)) {
        var opened = _root.pressDesktopSVGScene(editor, code);
    }
}


// EN: Edit the active label field as if replacing its full selection.
// RU: Отредактировать активное поле метки с заменой всего выделения.
function frameTestLabelText(editor, label) {
    var selected = _root.handleDesktopSVGIdKey(editor, 1, 65, 1, "", true);
    if (label) {
        var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, label, false);
    } else {
        var erased = _root.handleDesktopSVGIdKey(editor, 1, 8, 1, "", false);
    }
    var entered = _root.handleDesktopSVGIdKey(editor, 1, 13, 1, "", false);
}


// EN: Observe source and revision state before issuing each subsequent command.
// RU: Проверить исходник и ревизию перед каждой следующей командой.
function frameTestEdits(editor, step, view) {
    var scripts = view[9];
    if (!step * editor.sceneOpen * !!_root.findSVGObject(1, "hero.card")) {
        var movie = _root.pressDesktopSVGScene(editor, 4);
        frameTestReopen = !!view[6];
        if (frameTestReopen) {
            var seek = _root.pressDesktopSVGScene(editor, 104);
            frameTestStep = 10;
        } else {
            frameTestStep = 23;
        }
    }
    if (!(step - 1) * !(scripts.join(",").indexOf("1")) * !(scripts.length - 1)) {
        if (view[10][1]) {
            var load = _root.frameTestPath(editor, 64, "invalid.as2");
            frameTestStep = 2;
        } else {
            var field = _root.frameTestOpenLabel(editor);
            var labeled = _root.frameTestLabelText(editor, "intro");
        }
    }
    if (!(step - 2) * !editor.sceneScriptTask * !editor.sceneNotice.indexOf("Frame 1 line 2")) {
        var seek = _root.pressDesktopSVGScene(editor, 104);
        frameTestStep = 3;
    }
    if (!(step - 3) * !(view[0] - 4)) {
        if (view[10][4]) {
            var load = _root.frameTestPath(editor, 64, "last.as2");
            frameTestStep = 4;
        } else {
            var field = _root.frameTestOpenLabel(editor);
            var duplicate = _root.frameTestLabelText(editor, "intro");
            frameTestStep = 32;
        }
    }
    if (!(step - 4) * !(scripts.length - 2) * !(scripts[1] - 4) * !(view[4] - 4)) {
        var edited = _root.pressDesktopSVGScene(editor, 67);
        frameTestStep = 31;
    }
    if (!(step - 5) * !(scripts.length - 1)) {
        var undo = _root.desktopSVGKeyCode(editor, 90, true);
        frameTestStep = 6;
    }
    if (!(step - 6) * !(scripts.length - 2) * !(scripts[1] - 4)) {
        var end = _root.pressDesktopSVGScene(editor, 106);
        frameTestStep = 33;
    }
    if (!(step - 7) * !(view[2].length - 2) * !(scripts.length - 2)) {
        var saved = _root.queueDesktopEditorKey(83, 1, true, true);
        frameTestStep = 8;
    }
    if (!(step - 8) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced)) {
        var testing = _root.frameTestBegin(editor);
    }
    if (!(step - 10) * !(view[0] - 4) * !(scripts[1] - 4)) {
        var edited = _root.pressDesktopSVGScene(editor, 67);
        frameTestStep = 26;
    }
    if (!(step - 11) * !editor.sceneScriptTask * !editor.sceneNotice.indexOf("AS2 source saved")) {
        var testing = _root.frameTestBegin(editor);
    }
    if (!(step - 9) * !editor.sceneExport * !editor.sceneNotice.indexOf("SWF saved")) {
        if (frameTestReopen) {
            frameTestStep = 12;
        } else {
            var seek = _root.pressDesktopSVGScene(editor, 101);
            frameTestStep = 18;
        }
    }
}


// EN: Retain a refused duplicate, and test that a label alone extends the
// movie. Clearing it and undoing the clear must restore the exact extent.
// RU: Сохранить поле с отклонённым повтором и проверить, что метка сама
// продлевает ролик. Удаление и отмена должны вернуть точную длину.
function frameTestLabels(editor, step, view) {
    var entry = editor.objectIdEdit;
    if (!(step - 32) * !!entry.error * !entry.error.indexOf("This label belongs to frame 1") * !view[10][4]) {
        var corrected = _root.frameTestLabelText(editor, "outro");
        frameTestStep = 3;
    }
    if (!(step - 33) * !(view[0] - 6)) {
        var field = _root.frameTestOpenLabel(editor);
        var labeled = _root.frameTestLabelText(editor, "end");
        frameTestStep = 34;
    }
    if (!(step - 34) * !!view[10][6] * !(view[4] - 6)) {
        var field = _root.frameTestOpenLabel(editor);
        var cleared = _root.frameTestLabelText(editor, "");
        frameTestStep = 35;
    }
    if (!(step - 35) * !view[10][6] * !(view[4] - 4)) {
        var undo = _root.desktopSVGKeyCode(editor, 90, true);
        frameTestStep = 36;
    }
    if (!(step - 36) * !!view[10][6] * !(view[4] - 6)) {
        var seek = _root.pressDesktopSVGScene(editor, 104);
        frameTestStep = 37;
    }
    if (!(step - 37) * !(view[0] - 4)) {
        var layer = _root.frameTestPath(editor, 10, "Other");
        frameTestStep = 7;
    }
}


// EN: Leave stock dispatch intact and close only after the export acknowledgement.
// RU: Сохранить штатную обработку и завершить лишь после подтверждения экспорта.
onTerminalEvent = function() {
    var delay = _root.frameTestTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.closed * !editor.pending * !editor.queue.length) {
        var step = frameTestStep;
        var edits = _root.frameTestEdits(editor, step, editor.frame[9]);
        var labels = _root.frameTestLabels(editor, step, editor.frame[9]);
        var drafted = _root.frameTestDraft(editor, step, editor.frame[9]);
        var preview = _root.frameTestPreview(editor, step, editor.frame[9]);
        var failed = _root.frameTestFailure(editor, step, editor.frame[9]);
        if (!(step - 12) * !desktopOutgoing) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            frameTestStep = 13;
            delay = 0;
        }
        if ((frameTestStep - step) * !!desktopOutgoing) {
            delay = 0;
        }
    }
    return delay;
};
