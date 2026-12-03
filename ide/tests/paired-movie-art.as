// Copyright (c) 2026 bhgv
// EN: Build a mixed group and two keyed poses using the normal scene controls.
// RU: Собрать смешанную группу и два ключевых положения штатными командами сцены.


// EN: Drive import, group, naming and movement one acknowledged step at a time.
// RU: Выполнить импорт, группировку, именование и движение по подтверждённым шагам.
function movieTestArtwork(editor, step, view, card) {
    if (!step * !!editor.scenePalette) {
        movieTestReopen = !!view[6];
        if (movieTestReopen) {
            var seek = _root.pressDesktopSVGScene(editor, 103);
            movieTestStep = 6;
        } else {
            var tab = _root.pressDesktopSVGScene(editor, 3);
            var opened = _root.pressDesktopSVGScene(editor, 53);
            var imported = _root.movieTestText(editor, "pixels.png");
            movieTestStep = 1;
        }
    }
    if (!(step - 1) * !(editor.frame[2].length - 2) * !(view[3].length - 1)) {
        var grouped = _root.pressDesktopSVGScene(editor, 58);
        var named = _root.movieTestText(editor, "Card");
        movieTestStep = 2;
    }
    if (!(step - 2) * !(view[3].length - 2) * !!editor.frame[5].length) {
        var field = _root.openDesktopSVGId(editor);
        var named = _root.movieTestText(editor, "card");
        movieTestStep = 3;
    }
    if (!(step - 3) * !!card * Math.max(0, card._width)) {
        movieTestCopyChange = editor.frame[6];
        var copied = _root.desktopSVGKeyCode(editor, 67, true);
        var pasted = _root.desktopSVGKeyCode(editor, 86, true);
        movieTestStep = 18;
    }
    if (!(step - 18) * !!card * !(editor.frame[6] - movieTestCopyChange - 1) * !(view[3].length - 2)) {
        var tab = _root.pressDesktopSVGScene(editor, 2);
        var seek = _root.pressDesktopSVGScene(editor, 105);
        var copied = _root.pressDesktopSVGScene(editor, 23);
        movieTestStep = 4;
    }
    if (!(step - 4) * !(view[0] - 5) * !(view[2][0][2].length - 2) * !!card) {
        var down = _root.queueDesktopEditorJob(editor, ["point", 1, 200, 190, 2, false], false);
        var up = _root.queueDesktopEditorJob(editor, ["point", 3, 380, 280, 2, false], false);
        movieTestStep = 5;
    }
    if (!(step - 5) * !!card * !(card.transform.matrix.tx - 180)) {
        if (view[10][5]) {
            var seek = _root.pressDesktopSVGScene(editor, 101);
            var tween = _root.pressDesktopSVGScene(editor, 26);
            var stopped = _root.pressDesktopSVGScene(editor, 27);
            var middle = _root.pressDesktopSVGScene(editor, 103);
            movieTestStep = 6;
        } else {
            var field = _root.pressDesktopSVGScene(editor, 28);
            var labeled = _root.movieTestText(editor, "destination");
        }
    }
}
