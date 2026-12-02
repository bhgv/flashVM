// Copyright (c) 2026 bhgv
// EN: Exercise scene controls, native pixels, shared symbols and playback in a real desktop.
// RU: Проверить управление сценой, нативные пиксели, символы и проигрывание в desktop.

// EN/RU: Move a keyed placement / Изменить положение в ключевом кадре.
function sceneTestTimeline(editor, step, view, badge) {
    if (!(step - 7) * !!badge * Math.max(0, badge._width)) {
        var layers = _root.pressDesktopSVGScene(editor, 1);
        var hidden = _root.pressDesktopSVGScene(editor, 12);
        sceneTestStep = 20;
    }
    if (!(step - 20) * !badge * !view[2][1][1]) {
        var shown = _root.pressDesktopSVGScene(editor, 12);
        sceneTestStep = 21;
    }
    if (!(step - 21) * !!badge * Math.max(0, badge._width)) {
        var timeline = _root.pressDesktopSVGScene(editor, 2);
        var sought = _root.pressDesktopSVGScene(editor, 102);
        sceneTestStep = 8;
    }
    if (!(step - 8) * !(view[0] - 2)) {
        var key = _root.pressDesktopSVGScene(editor, 23);
        sceneTestStep = 9;
    }
    if (!(step - 9) * !(view[2][1][2].length - 2)) {
        var down = _root.queueDesktopEditorJob(editor, ["point", 1, 104, 100, 2, false], false);
        var moved = _root.queueDesktopEditorJob(editor, ["point", 3, 224, 120, 2, false], false);
        sceneTestStep = 10;
    }
    if (!(step - 10) * !!badge * !(badge.transform.matrix.tx - 190)) {
        var sought = _root.pressDesktopSVGScene(editor, 101);
        sceneTestStep = 11;
    }
    if (!(step - 11) * !(view[0] - 1) * !!badge * !(badge.transform.matrix.tx - 70)) {
        var played = _root.pressDesktopSVGScene(editor, 22);
        sceneTestStep = 12;
    }
}


// EN/RU: Accept completed playback and persistence / Проверить проигрывание и сохранение.
function sceneTestSave(editor, step, view, badge) {
    if (!(step - 12) * !(view[0] - 2) * !!badge * !(badge.transform.matrix.tx - 190)) {
        if (sceneTestReopen) {
            sceneTestStep = 14;
        } else {
            var stopped = _root.pressDesktopSVGScene(editor, 22);
            var saved = _root.queueDesktopEditorKey(83, 1, true, true);
            sceneTestStep = 13;
        }
    }
    if (!(step - 13) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced)) {
        sceneTestStep = 14;
    }
    if (!(step - 14) * !desktopOutgoing) {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        sceneTestStep = 15;
    }
}
