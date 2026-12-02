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
            [size * index, 18, size, 17], !(index - view[1]));
        index = index + 1;
    }
    var visibility = "Show";
    if (layers[view[1]][1]) {
        visibility = "Hide";
    }
    var commands = _root.paintDesktopSVGSceneRow(panel, 37, width, [10, 11, 12, 13, 14, 15],
        ["Add", "Rename", visibility, "Front", "Back", "Delete"]);
};


// EN: Paint twelve selectable frame cells and the active layer's key markers.
// RU: Нарисовать двенадцать кадров для выбора и отметки ключей текущего слоя.
paintDesktopSVGTimeline = function(editor, panel, width, view) {
    var keys = view[2][view[1]][2];
    var marked = [];
    var at = 0;
    while (Math.max(0, keys.length - at)) {
        marked[keys[at]] = true;
        at = at + 1;
    }
    var size = Math.max(1, (width - 34) / 12);
    var start = editor.timelineOrigin;
    var at = 0;
    while (Math.max(0, 12 - at)) {
        var frame = start + at;
        var label = "" + frame;
        if (marked[frame]) {
            label = label + "*";
        }
        var made = _root.paintDesktopSVGSceneButton(panel, 100 + frame, label,
            [17 + at * size, 18, size, 18], !(frame - view[0]));
        at = at + 1;
    }
    var left = _root.paintDesktopSVGSceneButton(panel, 20, "<", [0, 18, 17, 18], false);
    var right = _root.paintDesktopSVGSceneButton(panel, 21, ">", [width - 17, 18, 17, 18], false);
    var playback = "Play";
    if (editor.scenePlaying) {
        playback = "Stop";
    }
    var commands = _root.paintDesktopSVGSceneRow(panel, 37, width, [22, 23, 24, 25],
        [playback, "Copy key", "Blank key", "Remove key"]);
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
    var left = _root.paintDesktopSVGSceneButton(panel, 50, "<", [0, 18, 17, 18], false);
    var title = _root.paintDesktopSVGSceneButton(panel, 51, name, [17, 18, width - 34, 18], true);
    var right = _root.paintDesktopSVGSceneButton(panel, 52, ">", [width - 17, 18, 17, 18], false);
    var commands = _root.paintDesktopSVGSceneRow(panel, 37, width, [53, 54, 55, 56, 57],
        ["Import", "Symbol", "Place", "Update", "Delete"]);
};
