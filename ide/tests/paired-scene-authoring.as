// Copyright (c) 2026 bhgv
// EN: Exercise scene controls, native pixels, shared symbols and playback in a real desktop.
// RU: Проверить управление сценой, нативные пиксели, символы и проигрывание в desktop.

sceneTestTerminal = onTerminalEvent; // EN/RU: Production dispatcher / штатный обработчик.
sceneTestStep = 0;                    // EN/RU: Sequence of accepted commands / ход команд.
sceneTestReopen = false;              // EN/RU: Initial source already had keys / исходник уже имел ключи.


// EN: Commit the supplied copied text through the pane's ordinary entry controls.
// RU: Передать скопированный текст через обычное поле ввода панели.
function sceneTestText(editor, name) {
    var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, name, false);
    var entered = _root.handleDesktopSVGIdKey(editor, 1, 13, 1, "", false);
}


// EN: Choose a stage object with actual tool and point messages.
// RU: Выбрать объект листа штатными сообщениями инструмента и указателя.
function sceneTestPick(editor, x, y) {
    var tool = _root.queueDesktopSVGTool(editor, 18, 0, 0);
    var down = _root.queueDesktopEditorJob(editor, ["point", 1, x, y, 2, false], false);
    var up = _root.queueDesktopEditorJob(editor, ["point", 3, x, y, 2, false], false);
}


// EN: Observe the live scene and act only once per completed worker revision.
// RU: Наблюдать живую сцену и выполнять действие после ответа потока.
function sceneTestLibrary(editor, step, view, plate, copy, badge) {
    if (!step * !!plate * !!editor.scenePalette) {
        sceneTestReopen = !!view[6];
        if (sceneTestReopen) {
            if (!!badge * !!copy * !(view[2].length - 2) * !(view[4] - 2) * !(badge.transform.matrix.tx - 70)) {
                var timeline = _root.pressDesktopSVGScene(editor, 2);
                var seek = _root.pressDesktopSVGScene(editor, 102);
                sceneTestStep = 12;
            }
        } else {
            var picked = _root.sceneTestPick(editor, 210, 190);
            sceneTestStep = 1;
        }
    }
    if (!(step - 1) * !!editor.frame[5].length) {
        var library = _root.pressDesktopSVGScene(editor, 3);
        var named = _root.pressDesktopSVGScene(editor, 54);
        var entered = _root.sceneTestText(editor, "Plate");
        sceneTestStep = 2;
    }
    if (!(step - 2) * !(view[3].length - 1) * !!plate) {
        var placed = _root.pressDesktopSVGScene(editor, 55);
        sceneTestStep = 3;
    }
    if (!(step - 3) * !(editor.frame[2].length - 2) * !!editor.frame[5].length) {
        var field = _root.openDesktopSVGId(editor);
        var named = _root.sceneTestText(editor, "plate_copy");
        sceneTestStep = 4;
    }
    if (!(step - 5) * !(view[2].length - 2)) {
        var library = _root.pressDesktopSVGScene(editor, 3);
        var importButton = _root.pressDesktopSVGScene(editor, 53);
        var opened = _root.sceneTestText(editor, "scene-pixels.png");
        sceneTestStep = 6;
    }
    if (!(step - 6) * !(view[3].length - 2) * !!editor.frame[5].length) {
        var field = _root.openDesktopSVGId(editor);
        var named = _root.sceneTestText(editor, "badge");
        sceneTestStep = 7;
    }
}


// EN: Give the real terminal the first turn and schedule only real pending work.
// RU: Сначала передать ход штатному обработчику и планировать только реальную работу.
onTerminalEvent = function() {
    var delay = _root.sceneTestTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.closed * !editor.pending) {
        var step = sceneTestStep;
        var view = editor.frame[9];
        var plate = _root.findSVGObject(1, "plate");
        var copy = _root.findSVGObject(1, "plate_copy");
        var badge = _root.findSVGObject(1, "badge");
        var library = _root.sceneTestLibrary(editor, step, view, plate, copy, badge);
        var definition = _root.sceneTestDefinition(editor, step, plate, copy);
        var timeline = _root.sceneTestTimeline(editor, step, view, badge);
        var save = _root.sceneTestSave(editor, step, view, badge);
        if ((sceneTestStep - step) * !!desktopOutgoing) {
            delay = 0;
        }
        if (!(sceneTestStep - 14)) {
            delay = 0;
        }
    }
    return delay;
};
