// Copyright (c) 2026 bhgv
// EN: Check isolated playback, return to editing and a guest execution error.
// RU: Проверить отдельное проигрывание, возврат к правкам и ошибку гостя.


// EN: Open the frame editor before applying the accepted draft and testing it.
// RU: Открыть редактор перед применением принятого черновика и его проверкой.
function frameTestBegin(editor) {
    var edited = _root.pressDesktopSVGScene(editor, 67);
    frameTestStep = 28;
}


// EN: Observe the guest raster and frame transitions while the author's playhead
// and globals stay at the original edit state. Exit by Esc and export that state.
// RU: Проверить растр и переходы гостя при прежнем курсоре и globals редактора.
// Выйти через Esc и экспортировать исходное состояние.
function frameTestPreview(editor, step, view) {
    var guest = editor.sceneMovie;
    if (!!guest.image * !!editor.movieWindow.pane.testStage *
        !editor.paper.getInstanceAtDepth(20) * !(view[0] - 4) * !_root.frameTestGuestProof) {
        var first = guest.image.getPixel(145, 135);
        var last = guest.image.getPixel(265, 135);
        if (!(step - 14) * !(guest.frame - 1) * !(first - 14697540) * !(last - 16777215)) {
            frameTestStep = 15;
        }
        if (!(step - 15) * !(guest.frame - 4) * !(last - 14697540) * !(first - 16777215)) {
            frameTestStep = 16;
        }
        if (!(step - 16) * !(guest.frame - 1) * !(first - 14697540) * !(last - 16777215)) {
            var escaped = _root.handleDesktopSVGKey(editor, 1, 27, 1, "", false);
            frameTestStep = 17;
        }
    }
    if (!(step - 17) * !editor.sceneTesting * !editor.sceneMovie * !editor.movieWindow * !(view[0] - 4) *
        !editor.paper.getInstanceAtDepth(20)) {
        var name = "actions.swf";
        if (frameTestReopen) {
            name = "reopened.swf";
        }
        var exported = _root.frameTestPath(editor, 63, name);
        frameTestStep = 9;
    }
}


// EN: Stop a script that exhausts its guest budget, then undo and save normally.
// RU: Остановить скрипт, исчерпавший бюджет гостя, затем отменить и сохранить правку.
function frameTestFailure(editor, step, view) {
    if (!(step - 18) * !(view[0] - 1)) {
        var source = _root.frameTestPath(editor, 64, "loop.as2");
        frameTestStep = 19;
    }
    if (!(step - 19) * !editor.sceneScriptTask * !editor.sceneNotice) {
        var tested = _root.pressDesktopSVGScene(editor, 62);
        frameTestStep = 20;
    }
    if (!(step - 20) * !editor.sceneTesting * !editor.sceneNotice.indexOf("Test stopped near frame 1") *
        !!editor.movieWindow * !editor.movieWindow.pane.testStage *
        !editor.paper.getInstanceAtDepth(20)) {
        var reverted = _root.desktopSVGKeyCode(editor, 90, true);
        frameTestStep = 21;
    }
    if (!(step - 21)) {
        var saved = _root.queueDesktopEditorKey(83, 1, true, true);
        frameTestStep = 22;
    }
    if (!(step - 22) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced)) {
        frameTestStep = 12;
    }
}
