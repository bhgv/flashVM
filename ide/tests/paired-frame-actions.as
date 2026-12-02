// Copyright (c) 2026 bhgv
// EN: Edit, save, reopen and run frame code through the paired IDE.
// RU: Редактировать, сохранять, открывать и исполнять код кадров в парной IDE.

frameTestTerminal = onTerminalEvent; // EN/RU: Production dispatcher / штатный обработчик.
frameTestStep = 0;                    // EN/RU: Current acknowledged step / подтверждённый шаг.
frameTestReopen = false;              // EN/RU: Source came from a project / исходники из проекта.


// EN: Supply a path through the same field used for native paste and Enter.
// RU: Ввести путь через поле, обслуживающее обычную вставку и Enter.
function frameTestPath(editor, code, name) {
    var opened = _root.pressDesktopSVGScene(editor, code);
    var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, name, false);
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
            var load = _root.frameTestPath(editor, 64, "first.as2");
            frameTestStep = 1;
        }
    }
    if (!(step - 1) * !(scripts.join(",").indexOf("1")) * !(scripts.length - 1)) {
        var load = _root.frameTestPath(editor, 64, "invalid.as2");
        frameTestStep = 2;
    }
    if (!(step - 2) * !editor.sceneScriptTask * !editor.sceneNotice.indexOf("Frame 1 line 2")) {
        var seek = _root.pressDesktopSVGScene(editor, 104);
        frameTestStep = 3;
    }
    if (!(step - 3) * !(view[0] - 4)) {
        var load = _root.frameTestPath(editor, 64, "last.as2");
        frameTestStep = 4;
    }
    if (!(step - 4) * !(scripts.length - 2) * !(scripts[1] - 4) * !(view[4] - 4)) {
        var clear = _root.pressDesktopSVGScene(editor, 65);
        frameTestStep = 5;
    }
    if (!(step - 5) * !(scripts.length - 1)) {
        var undo = _root.desktopSVGKeyCode(editor, 90, true);
        frameTestStep = 6;
    }
    if (!(step - 6) * !(scripts.length - 2) * !(scripts[1] - 4)) {
        var layer = _root.frameTestPath(editor, 10, "Other");
        frameTestStep = 7;
    }
    if (!(step - 7) * !(view[2].length - 2) * !(scripts.length - 2)) {
        var saved = _root.queueDesktopEditorKey(83, 1, true, true);
        frameTestStep = 8;
    }
    if (!(step - 8) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced)) {
        var testing = _root.frameTestBegin(editor);
    }
    if (!(step - 10) * !(view[0] - 4) * !(scripts[1] - 4)) {
        var recovered = _root.frameTestPath(editor, 66, "recovered.as2");
        frameTestStep = 11;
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


// EN: Leave stock dispatch intact and close only after the export acknowledgement.
// RU: Сохранить штатную обработку и завершить лишь после подтверждения экспорта.
onTerminalEvent = function() {
    var delay = _root.frameTestTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.closed * !editor.pending * !editor.queue.length) {
        var step = frameTestStep;
        var edits = _root.frameTestEdits(editor, step, editor.frame[9]);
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
