// Copyright (c) 2026 bhgv
// EN: Show layers in paint order with individual visibility and lock controls.
// RU: Показывать слои в порядке наложения с отдельным управлением видимостью и блокировкой.


// EN: Draw the visible layer rows from view in editor's palette and append the edit commands.
// RU: Нарисовать видимые строки слоёв из view в палитре редактора и добавить команды правки.
paintDesktopSVGLayers = function(editor, panel, width, view) {
    var columns = [0, Math.floor(width * 0.62), Math.floor(width * 0.81)];
    var header = _root.paintDesktopSVGListHeader(editor, panel, width, ["Layer", "Visible", "Lock"], columns);
    var layers = view[2];
    var rows = editor.scenePalette.listRows;
    var row = 0;
    while (row < rows) {
        var index = layers.length - 1 - editor.sceneListTop[1] - row;
        var layer = layers[index];
        var item = _root.paintDesktopSVGListRow(panel, 30 + index, row, width, index == view[1]);
        var title = _root.paintDesktopSVGListText(item, 1, layer[0], 6, columns[1] - 8, 2504237);
        var visible = "Hidden";
        if (layer[1]) {
            visible = "Shown";
        }
        var lock = "Unlocked";
        if (layer[5]) {
            lock = "Locked";
        }
        var visibility = _root.paintDesktopSVGSceneButton(panel, desktopSVGSceneVisibleID + index,
            visible, [columns[1], item._y + 1, columns[2] - columns[1], 19], layer[1]);
        var locking = _root.paintDesktopSVGSceneButton(panel, desktopSVGSceneLockID + index,
            lock, [columns[2], item._y + 1, width - columns[2], 19], layer[5]);
        row = row + 1;
    }
    var footer = editor.scenePalette.sceneFooter - 20;
    var commands = _root.paintDesktopSVGSceneRow(panel, footer, width, [10, 11, 13, 14, 15, 72],
        ["Add", "Rename", "Front", "Back", "Delete", "Objects"]);
};


// EN: Send the name from the displayed layer to the worker. Commands on another row
// preserve the active layer and cannot land on a different row after reordering.
// RU: Передать потоку имя показанного слоя. Команда другой строки сохраняет активный
// слой и после перестановки не попадёт в соседнюю строку.
pressDesktopSVGLayerRow = function(editor, layers, code) {
    var visibility = code - desktopSVGSceneVisibleID;
    var lock = code - desktopSVGSceneLockID;
    if (visibility >= 0 && visibility < layers.length) {
        var toggled = _root.queueDesktopScene(editor, "layerVisible", layers[visibility][0]);
    }
    if (lock >= 0 && lock < layers.length) {
        var toggled = _root.queueDesktopScene(editor, "layerLock", layers[lock][0]);
    }
};
