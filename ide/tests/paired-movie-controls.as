// Copyright (c) 2026 bhgv
// EN: Author a link button, trigger it in preview and export the acknowledged scene.
// RU: Создать кнопку перехода, проверить её в сцене и экспортировать снимок.


// EN: Verify the tween midpoint and add the button on its own layer.
// RU: Проверить середину движения и добавить кнопку в отдельный слой.
function movieTestButton(editor, step, view, card) {
    if (!(step - 6) * !(view[0] - 3) * !!card * !(card.transform.matrix.tx - 90) *
        !(card.transform.matrix.ty - 45)) {
        if (movieTestReopen) {
            var test = _root.pressDesktopSVGScene(editor, 62);
            movieTestStep = 11;
        } else {
            var seek = _root.pressDesktopSVGScene(editor, 101);
            var layer = _root.pressDesktopSVGScene(editor, 10);
            var named = _root.movieTestText(editor, "Controls");
            movieTestStep = 7;
        }
    }
    if (!(step - 7) * !(view[2].length - 2) * !(view[1] - 1)) {
        var tool = _root.queueDesktopSVGTool(editor, 2, 0, 0);
        if (!editor.frame[3][3]) {
            var filled = _root.queueDesktopSVGTool(editor, 15, 0, 0);
        }
        var down = _root.queueDesktopEditorJob(editor, ["point", 1, 420, 80, 2, false], false);
        var up = _root.queueDesktopEditorJob(editor, ["point", 3, 570, 170, 2, false], false);
        movieTestStep = 8;
    }
    if (!(step - 8) * !(editor.frame[2].length - 2)) {
        var tool = _root.queueDesktopSVGTool(editor, 18, 0, 0);
        var down = _root.queueDesktopEditorJob(editor, ["point", 1, 450, 110, 2, false], false);
        var up = _root.queueDesktopEditorJob(editor, ["point", 3, 450, 110, 2, false], false);
        movieTestStep = 9;
    }
    if (!(step - 9) * !!editor.frame[5].length) {
        var field = _root.openDesktopSVGId(editor);
        var named = _root.movieTestText(editor, "jump");
        var panel = _root.pressDesktopSVGScene(editor, 4);
        var assigned = _root.pressDesktopSVGScene(editor, 60);
        var target = _root.movieTestText(editor, "destination");
        movieTestStep = 10;
    }
    if (!(step - 10) * !(view[8] - 5)) {
        var test = _root.pressDesktopSVGScene(editor, 62);
        movieTestStep = 11;
    }
}


// EN: Verify the guest's authored stop and button, then export the untouched document.
// RU: Проверить остановку и кнопку гостя, затем экспортировать исходный документ.
function movieTestPreview(editor, step, view, card) {
    var guest = editor.sceneMovie;
    if (!(step - 11) * !!guest.image * !(guest.frame - 1)) {
        var point = [];
        point.x = 450 * editor.scale;
        point.y = 110 * editor.scale;
        var world = editor.paper.localToGlobal(point);
        var down = _root.pressDesktopSVGMovie(editor, [true, 450, 110], 2, 1);
        var up = _root.releaseDesktopSVGMovie(2, 1, 3, false, point.x, point.y);
        movieTestStep = 12;
    }
    if (!(step - 12) * !!guest.image * !(guest.frame - 5) *
        !(guest.image.getPixel(275, 185) - 889562) * !!card) {
        var stopped = _root.pressDesktopSVGScene(editor, 62);
        if (!movieTestReopen) {
            var saved = _root.queueDesktopEditorKey(83, 1, true, true);
        }
        movieTestStep = 13;
    }
    if (!(step - 13) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced)) {
        var field = _root.pressDesktopSVGScene(editor, 63);
        var name = "card.swf";
        if (movieTestReopen) {
            name = "card-reopened.swf";
        }
        var exported = _root.movieTestText(editor, name);
        movieTestStep = 14;
    }
    if (!(step - 14) * !editor.sceneExport * !editor.sceneNotice.indexOf("SWF saved")) {
        if (movieTestReopen) {
            movieTestStep = 16;
        } else {
            var field = _root.pressDesktopSVGScene(editor, 63);
            var exported = _root.movieTestText(editor, "card.swf");
            movieTestStep = 15;
        }
    }
    if (!(step - 15) * !editor.sceneExport * !editor.sceneNotice.indexOf("Export failed")) {
        movieTestStep = 16;
    }
}
