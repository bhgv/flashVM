// Copyright (c) 2026 bhgv
// EN: Check draft typing, compiler refusal, accepted edits and cancel after reopen.
// RU: Проверить ввод черновика, отказ компилятора, применение и отмену после открытия.


// EN: Use the normal source editor selection and committed text commands.
// RU: Использовать штатные команды выделения и ввода текста редактора исходников.
function frameTestReplaceDraft(editor, text) {
    var selected = _root.handleDesktopSVGKey(editor, 1, 65, 1, "", true);
    var typed = _root.handleDesktopSVGKey(editor, 4, 0, 0, text, false);
}


// EN: Follow acknowledged editor replies. Read the malformed text inserted
// by SDL, correct it in place and verify that the original file round-trips.
// RU: Следить за подтверждениями редактора. Прочитать ошибочный текст от
// SDL, исправить его на месте и проверить сохранение исходных байтов.
function frameTestDraft(editor, step, view) {
    var draft = editor.frameDraft;
    var shown = draft.frame[2];
    if (!(step - 23) * !(draft.number - 1) * !!shown * !(shown.indexOf("// Черновик\n_root.phase = ;\n"))) {
        var started = _root.applyDesktopSVGFrameEditor(editor, false);
        frameTestStep = 24;
    }
    if (!(step - 24) * !view[9].length * !draft.applying *
        !(draft.message.indexOf("line 2")) * !(shown.indexOf("// Черновик"))) {
        var corrected = _root.frameTestReplaceDraft(editor, frameTestTypedSource);
        var started = _root.handleDesktopSVGKey(editor, 1, 83, 1, "", true);
        frameTestStep = 25;
    }
    if (!(step - 25) * !draft * !(view[9].length - 1) * !(view[9][0] - 1)) {
        var undone = _root.desktopSVGKeyCode(editor, 90, true);
        frameTestStep = 29;
    }
    if (!(step - 29) * !view[9].length) {
        var redone = _root.desktopSVGKeyCode(editor, 89, true);
        frameTestStep = 30;
    }
    if (!(step - 30) * !(view[9].length - 1) * !(view[9][0] - 1)) {
        frameTestStep = 1;
    }
    if (!(step - 26) * !!draft.frame * !(draft.number - 4) *
        !(draft.original.length - frameTestLastHex.length) * !draft.original.indexOf(frameTestLastHex)) {
        var discarded = _root.frameTestReplaceDraft(editor, "_root.stop();");
        frameTestStep = 27;
    }
    if (!(step - 27) * !(shown.indexOf("_root.stop();")) * !(shown.length - 13)) {
        var escaped = _root.handleDesktopSVGKey(editor, 1, 27, 1, "", false);
        var recovered = _root.frameTestPath(editor, 66, "recovered.as2");
        frameTestStep = 11;
    }
    if (!(step - 28) * !!draft.frame * !(draft.number - 4) *
        !(draft.original.length - frameTestLastHex.length) * !draft.original.indexOf(frameTestLastHex)) {
        var tested = _root.handleDesktopSVGKey(editor, 1, 13, 1, "", true);
        frameTestStep = 14;
    }
    if (!(step - 31) * !!draft.frame * !(draft.number - 4)) {
        var selected = _root.handleDesktopSVGKey(editor, 1, 65, 1, "", true);
        var removed = _root.handleDesktopSVGKey(editor, 1, 46, 1, "", false);
        var applied = _root.applyDesktopSVGFrameEditor(editor, false);
        frameTestStep = 5;
    }
}
