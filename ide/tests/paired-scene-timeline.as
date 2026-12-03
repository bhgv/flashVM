// Copyright (c) 2026 bhgv
// EN: Verify the native grid selection, frame-code binding and a blank-key edit.
// RU: Проверить нативный выбор в сетке, привязку кода и добавление пустого ключа.

sceneTimelineTestTerminal = onTerminalEvent; // EN/RU: Stock dispatcher / штатный обработчик.
sceneTimelineTestStep = 0;                    // EN/RU: Acknowledged step / подтверждённый шаг.


// EN: Use the frame and layer selected by actual SDL input, then save an edit.
// RU: Взять кадр и слой, выбранные событиями SDL, затем сохранить правку.
onTerminalEvent = function() {
    var delay = _root.sceneTimelineTestTerminal();
    var step = sceneTimelineTestStep;
    var editor = desktopSVG[1];
    var view = editor.frame[9];
    if (desktopReady * !!editor.frame * !editor.pending * !editor.queue.length) {
        var draft = editor.frameDraft;
        var code = draft.frame[2];
        if (!step * !(view[0] - 9) * !(view[1] - 1) * !(draft.number - 9) * !!code *
            !code.indexOf("// Timeline fixture\n_root.stop();\n") * !editor.frame[6]) {
            var escaped = _root.handleDesktopSVGKey(editor, 1, 27, 1, "", false);
            var blanked = _root.pressDesktopSVGScene(editor, 24);
            sceneTimelineTestStep = 1;
        }
        var actor = view[2][1];
        if (!(step - 1) * !(view[0] - 9) * !(view[1] - 1) * !(actor[2][2] - 9) * !!actor[4][2]) {
            var saved = _root.queueDesktopEditorKey(83, 1, true, true);
            sceneTimelineTestStep = 2;
        }
        if (!(step - 2) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced) * !desktopOutgoing) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            sceneTimelineTestStep = 3;
        }
        if ((sceneTimelineTestStep - step) * !!desktopOutgoing) {
            delay = 0;
        }
    }
    return delay;
};
