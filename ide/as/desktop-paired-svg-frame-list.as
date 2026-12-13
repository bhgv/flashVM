// Copyright (c) 2026 bhgv
// EN: Show the selected layer's frames as an ordered scrollable list.
// RU: Показывать кадры выбранного слоя в прокручиваемом списке по порядку.


// EN: Describe the key or exposure at frame on the copied layer through the authored extent.
// RU: Описать ключ или экспозицию кадра в копии слоя до конца авторского диапазона.
desktopSVGFrameListState = function(layer, key, frame, extent) {
    var title = "—";
    if (frame <= extent) {
        var flags = layer[3][key] | 0;
        if (frame == layer[2][key]) {
            title = "Key";
            if (layer[4][key]) {
                title = "Blank key";
            }
            if (flags & 2) {
                title = title + " · Stop";
            }
        } else {
            if (!layer[4][key]) {
                title = "Hold";
            }
            if (key + 1 < layer[2].length) {
                if (flags & 1) {
                    title = "Motion tween";
                }
                if (flags & 4) {
                    title = "Shape tween";
                }
            }
        }
    }
    return title;
};


// EN: Paint one vertical page from the current layer. Row IDs reuse the ruler's frame commands.
// RU: Нарисовать вертикальную страницу текущего слоя. ID строк совпадают с командами кадров шкалы.
paintDesktopSVGFrameList = function(editor, panel, width, view) {
    var layer = view[2][view[1]];
    var columns = [0, Math.floor(width * 0.18), Math.floor(width * 0.48)];
    var header = _root.paintDesktopSVGListHeader(editor, panel, width, ["Frame", "Exposure", layer[0]], columns);
    var scripts = [];
    var at = 0;
    while (at < view[9].length) {
        scripts[view[9][at]] = true;
        at = at + 1;
    }
    var row = 0;
    var key = 0;
    var first = editor.sceneListTop[2] + 1;
    var onion = _root.desktopSVGOnionActive(editor);
    while (row < editor.scenePalette.listRows) {
        var frame = first + row;
        while (key + 1 < layer[2].length && layer[2][key + 1] <= frame) {
            key = key + 1;
        }
        var item = _root.paintDesktopSVGListRow(panel, 100 + frame, row, width, frame == view[0]);
        var number = _root.paintDesktopSVGListText(item, 1, "" + frame, 6, columns[1] - 8, 2504237);
        var state = _root.desktopSVGFrameListState(layer, key, frame, view[4]);
        var exposure = _root.paintDesktopSVGListText(item, 2, state, columns[1] + 6, columns[2] - columns[1] - 8, 2504237);
        var right = width - 8;
        if (scripts[frame]) {
            right = width - 42;
            var action = _root.paintDesktopSVGListText(item, 3, "AS2", right, 35, 6571572);
        }
        if (view[10][frame]) {
            var label = _root.paintDesktopSVGListText(item, 4, view[10][frame], columns[2] + 6, right - columns[2] - 8, 2504237);
        }
        if (onion && Math.abs(frame - view[0]) == 1 && frame <= view[4]) {
            var adjacent = 0;
            if (frame > view[0]) {
                adjacent = 1;
            }
            var mark = _root.paintDesktopSVGRect(item, 0, 0, 3, item._hitHeight, desktopSVGOnionColors[adjacent]);
        }
        row = row + 1;
    }
    var commands = _root.paintDesktopSVGTimelineCommands(editor, panel, editor.scenePalette.sceneFooter - 20, width);
};
