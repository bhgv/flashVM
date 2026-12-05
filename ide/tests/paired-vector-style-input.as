// Copyright (c) 2026 bhgv
// EN: Exercise the visual style window using its normal pointer route.
// RU: Проверить визуальное окно оформления через штатный ввод указателя.


// EN: Drive the visual style window through its stage-coordinate pointer route.
// RU: Провести ввод через экранные координаты окна оформления.
vectorAuthoringStylePointer = function(editor, phase, x, y) {
    var panel = editor.pane.getInstanceAtDepth(18);
    var point = [];
    point.x = x;
    point.y = y;
    var mapped = panel.localToGlobal(point);
    var offered = _root.routeDesktopSVGStylePointer(2, 1, phase, point.x, point.y);
};


// EN: Apply RGB, gradient, width and alpha, including a slider released on Apply.
// RU: Задать цвет, градиент, толщину и альфа-канал, отпустив ползунок над Apply.
vectorAuthoringVisualStyle = function(editor) {
    var opened = _root.pressDesktopSVGObjects(editor, 73);
    var width = editor.pane.getInstanceAtDepth(18).styleWidth;
    var jump = function(x, y) {
        var down = _root.vectorAuthoringStylePointer(editor, 2, x, y);
        var up = _root.vectorAuthoringStylePointer(editor, 3, x, y);
    };
    var slider = function(row, value) {
        var moved = jump(92 + (width - 104) * value, 60 + 19 * row);
    };
    var red = slider(0, 1);
    var green = slider(1, 0);
    var blue = slider(2, 0);
    var stroke = jump(6 + (width - 12) * 3 / 8, 36);
    var red = slider(0, 0);
    var green = slider(1, 0);
    var blue = slider(2, 1);
    var gradient = jump(6 + (width - 12) * 5 / 8, 36);
    var red = slider(0, 0);
    var green = slider(1, 1);
    var blue = slider(2, 0);
    var fillAlpha = slider(4, 4 / 5);
    var strokeAlpha = slider(5, 2 / 5);
    var down = _root.vectorAuthoringStylePointer(editor, 2, 92, 117);
    var release = _root.vectorAuthoringStylePointer(editor, 3, width - 106, 200);
    var good = !!editor.styleEdit * !editor.styleEdit.pending;
    if (good) {
        var weight = slider(3, 2 / 31);
        var apply = jump(width - 106, 200);
        good = !!editor.styleEdit.pending;
    }
    return good;
};
