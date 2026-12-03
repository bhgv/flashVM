// Copyright (c) 2026 bhgv
// EN: Verify timing validation, history and both players, then save and reopen the SVG.
// RU: Проверить ввод темпа, историю и оба проигрывателя, затем сохранить и открыть SVG.

movieTimingTerminal = onTerminalEvent; // EN/RU: Stock dispatcher / штатный обработчик.
movieTimingStep = 0;                    // EN/RU: Acknowledged event checkpoint / этап подтверждения.


// EN: Refuse zero FPS through the normal checked field, preserving both edits.
// RU: Отклонить нулевую частоту штатным полем, сохранив обе правки.
refuseMovieTimingFixture = function(editor) {
    var opened = _root.pressDesktopSVGScene(editor, 68);
    var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, "0", false);
    var submitted = _root.handleDesktopSVGIdKey(editor, 1, 13, 1, "", false);
};


// EN: Advance the same mounted scene through the copied replies of the live editor.
// RU: Провести подключённую сцену по подтверждённым ответам штатного редактора.
onTerminalEvent = function() {
    var delay = _root.movieTimingTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.pending * !editor.queue.length) {
        var view = editor.frame[9];
        var timing = view[11];
        var edited = editor.frame[6];
        var step = movieTimingStep;
        var custom = !(timing[0] - 6) * !(timing[1] - 18) * !(view[4] - 18);
        if (!step * custom) {
            if (edited) {
                var invalid = _root.refuseMovieTimingFixture(editor);
                movieTimingStep = 1;
            } else {
                var reopened = _root.exportDesktopSVGMovie(editor, "reopened-timing.swf");
                movieTimingStep = 9;
            }
        }
        var field = editor.objectIdEdit;
        if (!(step - 1) * custom * !(edited - 2) * !!field.error * !field.error.indexOf("Enter 1 to 60 FPS.")) {
            var closed = _root.handleDesktopSVGIdKey(editor, 1, 27, 1, "", false);
            var undone = _root.handleDesktopSVGKey(editor, 1, 90, 1, "", true);
            movieTimingStep = 2;
        }
        if (!(step - 2) * !(timing[0] - 6) * !timing[1] * !(view[4] - 9)) {
            var redone = _root.handleDesktopSVGKey(editor, 1, 89, 1, "", true);
            movieTimingStep = 3;
        }
        if (!(step - 3) * custom) {
            var labeled = _root.queueDesktopEditorJob(editor, ["frameLabel", 7, "hold"], false);
            var added = _root.queueDesktopScene(editor, "layerAdd", "Overlay");
            var selected = _root.queueDesktopScene(editor, "seek", 17);
            movieTimingStep = 4;
        }
        if (!(step - 4) * custom * !(view[0] - 17) * !(view[2].length - 4)) {
            var timeline = _root.pressDesktopSVGScene(editor, 2);
            var played = _root.pressDesktopSVGScene(editor, 22);
            movieTimingStep = 5;
        }
        if (!(step - 5) * editor.scenePlaying * !(view[0] - 18)) {
            var stopped = _root.pressDesktopSVGScene(editor, 22);
            var preview = _root.testDesktopSVGMovie(editor);
            movieTimingStep = 6;
        }
        if (!(step - 6) * editor.sceneTesting * !!editor.sceneMovie *
            !(editor.sceneMovie.frame - 17) * !(editor.sceneMovieRate - 6)) {
            var stopped = _root.stopDesktopSVGTest(editor);
            var exported = _root.exportDesktopSVGMovie(editor, "timing.swf");
            movieTimingStep = 7;
        }
        if (!(step - 7) * !editor.sceneExport) {
            var saved = _root.queueDesktopEditorKey(83, 1, true, true);
            movieTimingStep = 8;
        }
        var saved = !(step - 8) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced);
        if ((saved + !(step - 9) * !editor.sceneExport) * !desktopOutgoing) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            movieTimingStep = 10;
            delay = 0;
        }
    }
    return delay;
};
