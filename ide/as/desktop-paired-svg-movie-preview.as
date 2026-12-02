// Copyright (c) 2026 bhgv
// EN: Preview authored button hit regions and click transitions on the display owner.
// RU: Проверять области и переходы авторских кнопок во время просмотра сцены.


// EN: Enter test mode at frame one; playback starts only after that seek.
// RU: Начать проверку с первого кадра. Проигрывание ждёт перехода к нему.
testDesktopSVGMovie = function(editor) {
    if (editor.sceneTesting) {
        editor.sceneTesting = false;
    } else {
        editor.sceneTesting = true;
        editor.timelineOrigin = 1;
        var queued = _root.queueDesktopEditorJob(editor, ["scene", "seek", 1], function(result) {
            editor.scenePlaying = editor.sceneTesting;
            var updated = _root.applyDesktopSVG(editor, result);
        });
    }
};


// EN: Hit-test ready artwork in paint order. Map logical page coordinates
// into the retained clips even when the visible copy uses a zoomed bitmap.
// RU: Проверить готовые фигуры по порядку отрисовки. Преобразовать координаты
// листа в дерево клипов и при растровом показе увеличенного листа.
desktopSVGMovieHit = function(editor, point) {
    var match = false;
    if (point[0] * !!editor.paths) {
        var world = [];
        world.x = point[1];
        world.y = point[2];
        var moved = editor.paths.localToGlobal(world);
        var view = editor.frame;
        var index = view[2].length - 1;
        while (!match * Math.max(0, index + 1)) {
            var target = view[10][index];
            var state = editor.painted[view[2][index]];
            if (!!target * state.ready * state.clip.hitTest(world.x, world.y, true)) {
                match = [state.id, target, view[8][index]];
            }
            index = index - 1;
        }
    }
    return match;
};


// EN: Capture one preview press; canvas edits are suspended while testing.
// RU: Захватить нажатие в просмотре. Во время проверки правки листа приостановлены.
pressDesktopSVGMovie = function(editor, point, kind, code) {
    var button = _root.desktopSVGMovieHit(editor, point);
    desktopSVGMoviePress = [editor, kind, code, button];
};


// EN: Trigger the same ready button only if it receives both press and release.
// RU: Выполнить переход лишь при нажатии и отпускании на одной готовой кнопке.
releaseDesktopSVGMovie = function(kind, code, phase, down, x, y) {
    var capture = desktopSVGMoviePress;
    var handled = false;
    if (capture) {
        if (!(kind - capture[1]) * !(code - capture[2]) * !down) {
            handled = true;
            if (!(phase - 3)) {
                desktopSVGMoviePress = false;
                var editor = capture[0];
                if (!editor.closed * editor.sceneTesting * !!capture[3]) {
                    var point = _root.mapDesktopSVGPointer(editor, x, y);
                    var button = _root.desktopSVGMovieHit(editor, point);
                    var sameName = !!button[2] * !(button[2].length - capture[3][2].length) *
                        !button[2].indexOf(capture[3][2]);
                    if (!!button * (!(button[0] - capture[3][0]) + sameName) * !(button[1] - capture[3][1])) {
                        var stopped = _root.stopDesktopSVGPlayback(editor);
                        editor.timelineOrigin = 1 + 12 * Math.floor((button[1] - 1) / 12);
                        var moved = _root.queueDesktopScene(editor, "seek", button[1]);
                    }
                }
            }
        }
        if (!(kind - 8) * !(code - 6)) {
            desktopSVGMoviePress = false;
            handled = true;
        }
    }
    return handled;
};
