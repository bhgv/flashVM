// Copyright (c) 2026 bhgv
// EN: Exercise scene controls, native pixels, shared symbols and playback in a real desktop.
// RU: Проверить управление сценой, нативные пиксели, символы и проигрывание в desktop.

// EN: Update the shared definition from a temporary shaped path and remove that path.
// RU: Обновить общее определение временным контуром и удалить этот контур.
function sceneTestDefinition(editor, step, plate, copy) {
    if (!(step - 4) * !!copy) {
        var tool = _root.queueDesktopSVGTool(editor, 2, 0, 0);
        var fill = _root.queueDesktopSVGTool(editor, 15, 0, 0);
        var down = _root.queueDesktopEditorJob(editor, ["point", 1, 430, 120, 2, false], false);
        var up = _root.queueDesktopEditorJob(editor, ["point", 3, 600, 260, 2, false], false);
        sceneTestStep = 16;
    }
    if (!(step - 16) * !(editor.frame[2].length - 3)) {
        var picked = _root.sceneTestPick(editor, 510, 190);
        sceneTestStep = 17;
    }
    if (!(step - 17) * !!editor.frame[5].length) {
        var updated = _root.pressDesktopSVGScene(editor, 56);
        sceneTestStep = 18;
    }
    if (!(step - 18) * !!plate * !!copy) {
        var picked = _root.sceneTestPick(editor, 510, 190);
        var removed = _root.queueDesktopSVGTool(editor, 25, 0, 0);
        sceneTestStep = 19;
    }
    if (!(step - 19) * !(editor.frame[2].length - 2)) {
        var layers = _root.pressDesktopSVGScene(editor, 1);
        var added = _root.pressDesktopSVGScene(editor, 10);
        var named = _root.sceneTestText(editor, "Foreground");
        sceneTestStep = 5;
    }
}
