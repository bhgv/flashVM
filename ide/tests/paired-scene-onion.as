// Copyright (c) 2026 bhgv
// EN: Compare export with and without adjacent exposures in the live pane.
// RU: Сравнить экспорт с выключенной и включённой подсказкой в живой панели.

sceneOnionTestTerminal = onTerminalEvent; // EN/RU: Stock dispatcher / штатный обработчик.
sceneOnionTestStep = 0;                  // EN/RU: Export and save checkpoint / этап экспорта и сохранения.


// EN: Export from the ordinary editor, then save after the native workflow.
// RU: Выполнить штатный экспорт, затем сохранить после нативного сценария.
onTerminalEvent = function() {
    var delay = _root.sceneOnionTestTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.pending * !editor.queue.length) {
        var view = editor.frame[9];
        var step = sceneOnionTestStep;
        if (!step * !editor.onionEnabled) {
            var exported = _root.exportDesktopSVGMovie(editor, "without-onion.swf");
            sceneOnionTestStep = 1;
        }
        if (!(step - 1) * !(view[0] - 3) * !editor.frame[6] * !editor.sceneExport * !editor.scenePlaying *
            !!editor.onionLayers[0].paths._visible * !!editor.onionLayers[1].paths._visible) {
            var exported = _root.exportDesktopSVGMovie(editor, "with-onion.swf");
            sceneOnionTestStep = 2;
        }
        if (!(step - 2) * !editor.sceneExport) {
            var saved = _root.queueDesktopEditorKey(83, 1, true, true);
            sceneOnionTestStep = 3;
        }
        if (!(step - 3) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced) * !desktopOutgoing) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            sceneOnionTestStep = 4;
            delay = 0;
        }
    }
    return delay;
};
