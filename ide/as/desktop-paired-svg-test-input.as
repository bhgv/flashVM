// Copyright (c) 2026 bhgv
// EN: Forward pointer input to a frozen movie using the displayed stage coordinates.
// RU: Направлять указатель к снимку ролика в координатах показанной сцены.


// EN: Convert desktop pixels to stage pixels without the authoring camera or clamping.
// RU: Преобразовать пиксели окна в пиксели сцены без камеры редактора и обрезки.
mapDesktopSVGTestPointer = function(editor, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    var film = editor.movieWindow.pane.getInstanceAtDepth(6);
    var image = editor.sceneMovie.image;
    if (film) {
        var local = film.globalToLocal(point);
    }
    var inside = film && point.x >= 0 && point.x < image.width && point.y >= 0 && point.y < image.height;
    return [inside, point.x, point.y];
};


// EN: Deliver a transition to a current guest, preserving release outside its stage.
// RU: Передать событие текущему гостю, сохраняя отпускание за пределами сцены.
sendDesktopSVGTestPointer = function(editor, phase, point) {
    if (editor.sceneMovie) {
        if (!editor.sceneMovie.pointer(phase, point[1], point[2])) {
            var failed = _root.failDesktopSVGTest(editor, "Test stopped during mouse input");
        }
    }
};


// EN: Capture one primary press in test mode, including while its movie builds.
// RU: Захватить одно основное нажатие в проверке, включая время сборки.
pressDesktopSVGMovie = function(editor, point, kind, code) {
    desktopSVGMoviePress = [editor, kind, code];
    var sent = _root.sendDesktopSVGTestPointer(editor, 2, point);
};


// EN: Route plain hover and let the previous test see the pointer leave its page.
// RU: Направить наведение и передать предыдущей проверке выход указателя.
hoverDesktopSVGMovie = function(editor, x, y) {
    var match = false;
    if (editor.sceneMovie && !editor.remoteMovie && (!editor.sceneDebug || !editor.sceneMovie.debugStop)) {
        var point = _root.mapDesktopSVGTestPointer(editor, x, y);
        if (point[0]) {
            var sent = _root.sendDesktopSVGTestPointer(editor, 1, point);
            match = editor;
        }
    }
    var previous = desktopSVGMovieHover;
    if (previous && (!match || previous.slot != match.slot) &&
        (!previous.sceneDebug || !previous.sceneMovie.debugStop)) {
        var point = _root.mapDesktopSVGTestPointer(previous, x, y);
        var away = _root.sendDesktopSVGTestPointer(previous, 1, point);
    }
    desktopSVGMovieHover = match;
    return !!match;
};


// EN: Route a captured drag or release even if it leaves the test page.
// RU: Направить захваченное движение и отпускание даже за пределами листа.
releaseDesktopSVGMovie = function(kind, code, phase, down, x, y) {
    var capture = desktopSVGMoviePress;
    var handled = false;
    if (capture) {
        var editor = capture[0];
        if (!(kind - capture[1]) * !(code - capture[2]) * !down) {
            handled = true;
            var point = _root.mapDesktopSVGTestPointer(editor, x, y);
            if (!(phase - 3)) {
                desktopSVGMoviePress = false;
            }
            var sent = _root.sendDesktopSVGTestPointer(editor, phase, point);
        }
        if (!(kind - 8) * !(code - 6)) {
            desktopSVGMoviePress = false;
            var sent = _root.sendDesktopSVGTestPointer(editor, 3, [false, 0 - 1, 0 - 1]);
            handled = true;
        }
    }
    return handled;
};
