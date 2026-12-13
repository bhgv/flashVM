// Copyright (c) 2026 bhgv
// EN: Compose the timeline presentation and the movie commands.
// RU: Собирать выбранный вид таймлайна и команды ролика.


// EN: Compose one timeline presentation with the current worker projection.
// RU: Собрать выбранный вид таймлайна по текущему снимку потока.
paintDesktopSVGTimeline = function(editor, panel, width, view) {
    if (editor.timelineGridMode) {
        var grid = _root.paintDesktopSVGTimelineGrid(editor, panel, width, view);
    } else {
        var rows = _root.paintDesktopSVGFrameList(editor, panel, width, view);
    }
};


// EN: Lay out the common ruler and the visible slice of front-to-back tracks.
// RU: Разместить общую шкалу и видимую часть дорожек от передней к задней.
paintDesktopSVGTimelineGrid = function(editor, panel, width, view) {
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
    var commands = _root.paintDesktopSVGTimelineCommands(editor, panel, y, width);
};


// EN: Paint frame commands at y in either view of the same selected layer and playhead.
// RU: Нарисовать команды кадра на высоте y для обоих видов выбранного слоя и кадра.
paintDesktopSVGTimelineCommands = function(editor, panel, y, width) {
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
