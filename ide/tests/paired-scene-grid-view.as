// Copyright (c) 2026 bhgv
// EN: Choose the grid for native captures that explicitly exercise the horizontal ruler.
// RU: Выбирать сетку в нативных проверках горизонтальной шкалы времени.

sceneGridTestStock = _root.pressDesktopSVGScene; // EN/RU: Production command / штатная команда.


// EN: After opening Timeline in editor, use its existing button command to select Grid.
// RU: После открытия Timeline в редакторе выбрать Grid штатной командой её кнопки.
pressDesktopSVGScene = function(editor, code) {
    var changed = _root.sceneGridTestStock(editor, code);
    if (code == 2 && !editor.timelineGridMode) {
        var grid = _root.sceneGridTestStock(editor, desktopSVGSceneLayoutID);
    }
};
