// Copyright (c) 2026 bhgv
// EN: Route object appearance and geometry commands from their palette.
// RU: Направлять команды оформления и геометрии из палитры объектов.


// EN/RU: Draw artwork commands / Нарисовать команды для фигур.
paintDesktopSVGObjects = function(editor, panel, width, view) {
    var first = _root.paintDesktopSVGSceneRow(panel, 20, width, [73, 74, 75, 76],
        ["Style", "Union", "Subtract", "Intersect"]);
    var second = _root.paintDesktopSVGSceneRow(panel, 40, width, [77, 78, 79, 80, 81, 82],
        ["Left", "Center", "Right", "Top", "Middle", "Bottom"]);
    var numeric = _root.paintDesktopSVGNumericControls(editor, panel, width);
};


// EN: Dispatch a palette control with copied arguments to the document worker.
// RU: Направить команду палитры с копией аргументов потоку документа.
pressDesktopSVGObjects = function(editor, code) {
    if (Math.max(0, code - 89) * !Math.max(0, code - 99)) {
        var numeric = _root.pressDesktopSVGNumericControls(editor, code);
    }
    if (!(code - 70)) {
        var queued = _root.queueDesktopScene(editor, "keyShape", 0);
    }
    if (!(code - 71)) {
        var queued = _root.queueDesktopScene(editor, "layerLock", 0);
    }
    if (!(code - 72)) {
        editor.sceneTab = 5;
    }
    if (!(code - 73) * !!editor.frame[5][4]) {
        var style = _root.openDesktopSVGStyle(editor);
    }
    if (Math.max(0, code - 73) * !Math.max(0, code - 76)) {
        var queued = _root.queueDesktopScene(editor, "boolean", code - 74);
    }
    if (Math.max(0, code - 76) * !Math.max(0, code - 82)) {
        var queued = _root.queueDesktopScene(editor, "align", code - 77);
    }
};
