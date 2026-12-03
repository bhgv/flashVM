// Copyright (c) 2026 bhgv
// EN: Lay out layer selection, keyframe cells and library commands.
// RU: Размещать выбор слоёв, клетки ключевых кадров и команды библиотеки.


// EN: Draw the copied layer list and commands for its active track.
// RU: Нарисовать скопированный список слоёв и команды выбранной дорожки.
paintDesktopSVGLayers = function(editor, panel, width, view) {
    var layers = view[2];
    var size = width / layers.length;
    var index = 0;
    while (Math.max(0, layers.length - index)) {
        var name = layers[index][0];
        if (!layers[index][1]) {
            name = "(" + name + ")";
        }
        var item = _root.paintDesktopSVGSceneButton(panel, 30 + index, name,
            [size * index, 20, size, 19], !(index - view[1]));
        index = index + 1;
    }
    var visibility = "Show";
    if (layers[view[1]][1]) {
        visibility = "Hide";
    }
    var commands = _root.paintDesktopSVGSceneRow(panel, 40, width, [10, 11, 12, 13, 14, 15],
        ["Add", "Rename", visibility, "Front", "Back", "Delete"]);
};


// EN: Paint twelve selectable frame cells and the active layer's key markers.
// RU: Нарисовать двенадцать кадров для выбора и отметки ключей текущего слоя.
paintDesktopSVGTimeline = function(editor, panel, width, view) {
    var keys = view[2][view[1]][2];
    var marked = [];
    var scripts = [];
    var action = 0;
    while (Math.max(0, view[9].length - action)) {
        scripts[view[9][action]] = true;
        action = action + 1;
    }
    var flags = view[2][view[1]][3];
    var at = 0;
    while (Math.max(0, keys.length - at)) {
        marked[keys[at]] = 1 + flags[at];
        at = at + 1;
    }
    var size = Math.max(1, (width - 34) / 12);
    var start = editor.timelineOrigin;
    var at = 0;
    while (Math.max(0, 12 - at)) {
        var frame = start + at;
        var label = "" + frame;
        if (marked[frame]) {
            label = label + ["*", ">", "!", ">!"][marked[frame] - 1];
        }
        if (scripts[frame]) {
            label = label + "A";
        }
        var made = _root.paintDesktopSVGSceneButton(panel, 100 + frame, label,
            [17 + at * size, 20, size, 19], !(frame - view[0]));
        if (view[10][frame]) {
            var mark = made.createEmptyMovieClip("frameLabelMark", 2);
            var stripe = _root.paintDesktopSVGRect(mark, 3, 16, Math.max(1, made._hitWidth - 6), 2, 11705588);
        }
        at = at + 1;
    }
    var left = _root.paintDesktopSVGSceneButton(panel, 20, "<", [0, 20, 17, 19], false);
    var right = _root.paintDesktopSVGSceneButton(panel, 21, ">", [width - 17, 20, 17, 19], false);
    var playback = "Play";
    if (editor.scenePlaying) {
        playback = "Stop";
    }
    var commands = _root.paintDesktopSVGSceneRow(panel, 40, width, [22, 23, 24, 25, 26, 27],
        [playback, "Copy key", "Blank key", "Remove key", "Tween", "Stop key"]);
};


// EN: Draw one selected library entry and controls for importing and placing art.
// RU: Нарисовать выбранную запись библиотеки и команды импорта и размещения.
paintDesktopSVGLibrary = function(editor, panel, width, view) {
    var list = view[3];
    var choice = Math.max(0, Math.min(list.length - 1, editor.libraryCursor));
    var name = "Library empty";
    if (list.length) {
        name = list[choice][1] + "  " + (choice + 1) + "/" + list.length;
    }
    var left = _root.paintDesktopSVGSceneButton(panel, 50, "<", [0, 20, 17, 19], false);
    var title = _root.paintDesktopSVGSceneButton(panel, 51, name, [17, 20, width - 34, 19], true);
    var right = _root.paintDesktopSVGSceneButton(panel, 52, ">", [width - 17, 20, 17, 19], false);
    var commands = _root.paintDesktopSVGSceneRow(panel, 40, width, [53, 54, 58, 55, 56, 57],
        ["Import", "Symbol", "Group", "Place", "Update", "Delete"]);
};


// EN: Describe the authored frame, selected link or active test in the status row.
// RU: Показать в строке состояния кадр, переход выбранного объекта или проверку.
desktopSVGMovieStatus = function(editor, view) {
    var status = "Frame " + view[0];
    if (view[8]) {
        status = "Button target: frame " + view[8];
        if (view[10][view[8]]) {
            status = status + " · " + view[10][view[8]];
        }
    }
    if (editor.sceneTesting) {
        status = "Test movie";
        if (editor.sceneMovie) {
            status = "Testing frame " + editor.sceneMovie.frame;
        }
    }
    var marker = ("," + view[9].join(",") + ",").indexOf("," + view[0] + ",") + 1;
    if (marker * !editor.sceneTesting) {
        status = status + " · AS2";
    }
    return status;
};


// EN: Lay out source actions beside the test/export controls.
// RU: Разместить команды исходника рядом с проверкой и экспортом.
paintDesktopSVGMovie = function(editor, panel, width) {
    var test = "Test";
    if (editor.sceneTesting) {
        test = "Exit test";
    }
    var source = _root.paintDesktopSVGSceneRow(panel, 20, width, [67, 64, 66, 65],
        ["Edit AS2", "Load AS2", "Save AS2", "Clear AS2"]);
    var controls = _root.paintDesktopSVGSceneRow(panel, 40, width, [60, 61, 62, 63],
        ["Button", "Clear link", test, "Export SWF"]);
};
