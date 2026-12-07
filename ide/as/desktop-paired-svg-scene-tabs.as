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
        if (layers[index][5]) {
            name = name + " [L]";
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


// EN: Lay out the common ruler and the visible slice of front-to-back tracks.
// RU: Разместить общую шкалу и видимую часть дорожек от передней к задней.
paintDesktopSVGTimeline = function(editor, panel, width, view) {
    var grid = editor.scenePalette.timelineGrid;
    var ruler = _root.paintDesktopSVGTimelineRuler(editor, panel, width, view, grid);
    var row = 0;
    var y = 40;
    while (Math.max(0, grid[3] - row)) {
        var index = view[2].length - 1 - editor.timelineLayerTop - row;
        var drawn = _root.paintDesktopSVGTimelineLayer(editor, panel, view, grid, index, y);
        row = row + 1;
        y = y + desktopSVGTimelineRowHeight;
    }
    var playback = "Play";
    if (editor.scenePlaying) {
        playback = "Stop";
    }
    var labels = [playback, "Copy key", "Blank key", "Remove", "Tween", "Stop key"];
    if (Math.max(0, 330 - width)) {
        labels = [playback, "Copy", "Blank", "Del", "Tween", "Stop"];
    }
    var commands = _root.paintDesktopSVGSceneRow(panel, y, width, [22, 23, 24, 25, 26, 27], labels);
};


// EN: Draw one selected library entry and controls for importing and placing art.
// RU: Нарисовать выбранную запись библиотеки и команды импорта и размещения.
paintDesktopSVGLibrary = function(editor, panel, width, view) {
    var list = view[3];
    var choice = Math.max(0, Math.min(list.length - 1, editor.libraryCursor));
    var name = "Library empty";
    if (list.length) {
        var entry = list[choice];
        name = entry[1] + "  " + (choice + 1) + "/" + list.length;
        if (entry[3]) {
            name = name + " · " + entry[4];
        }
    }
    var left = _root.paintDesktopSVGSceneButton(panel, 50, "<", [0, 20, 17, 19], false);
    var title = _root.paintDesktopSVGSceneButton(panel, 51, name, [17, 20, width - 34, 19], true);
    var right = _root.paintDesktopSVGSceneButton(panel, 52, ">", [width - 17, 20, 17, 19], false);
    var commands = _root.paintDesktopSVGSceneRow(panel, 40, width, [53, 54, 58, 55, 56, 57],
        ["Import", "Symbol", "Group", "Place", "Update", "Delete"]);
    var edit = "Edit";
    if (view[12] * !(list[choice][0] - view[12])) {
        edit = "Done";
    }
    var clip = _root.paintDesktopSVGSceneRow(panel, 60, width, [59, 83, 84, 85],
        [edit, "Code", "Rename", "ID"]);
};


// EN: Describe the authored frame, selected link or active test in the status row.
// RU: Показать в строке состояния кадр, переход выбранного объекта или проверку.
desktopSVGMovieStatus = function(editor, view) {
    var status = "Frame " + view[0];
    if (view[8]) {
        status = "Button target: frame " + view[8];
        if (view[15]) {
            status = "Parent button target: frame " + view[8];
            if (!(view[15] + 1)) {
                status = "Stage button target: frame " + view[8];
            }
        }
        if (!view[15] * !!view[10][view[8]]) {
            status = status + " · " + view[10][view[8]];
        }
    }
    if (editor.sceneTesting) {
        status = "Test movie";
        if (editor.sceneMovie) {
            status = "Testing frame " + editor.sceneMovie.frame;
        }
        if (editor.sceneDebug) {
            status = "Movie debugger";
        }
    }
    var marker = ("," + view[9].join(",") + ",").indexOf("," + view[0] + ",") + 1;
    if (marker * !editor.sceneTesting) {
        status = status + " · AS2";
    }
    return status;
};


// EN: Lay out source, test, export and timing controls from the copied timeline.
// RU: Разместить исходник, проверку, экспорт и темп по скопированному таймлайну.
paintDesktopSVGMovie = function(editor, panel, width, view) {
    var test = "Test";
    var debug = "Debug";
    if (editor.sceneTesting) {
        if (editor.sceneDebug) {
            debug = "Exit debug";
        } else {
            test = "Exit test";
        }
    }
    var source = _root.paintDesktopSVGSceneRow(panel, 20, width, [67, 64, 66, 65],
        ["Edit AS2", "Load AS2", "Save AS2", "Clear AS2"]);
    var controls = _root.paintDesktopSVGSceneRow(panel, 40, width, [60, 61, 62, 87, 63],
        ["Button", "Clear link", test, debug, "Export SWF"]);
    var timing = view[11];
    var length = "Frames " + view[4] + " (Auto)";
    if (timing[1]) {
        length = "Frames " + view[4] + " (min " + timing[1] + ")";
    }
    var rate = timing[0] + " FPS";
    if (view[12]) {
        rate = rate + " from Stage";
    }
    var settings = _root.paintDesktopSVGSceneRow(panel, 60, width, [68, 69, 89], [rate, length, "Output"]);
};
