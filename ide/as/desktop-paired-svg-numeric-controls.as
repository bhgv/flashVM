// Copyright (c) 2026 bhgv
// EN: Expose exact page-relative positions, shifts and dimensions in the Objects palette.
// RU: Показывать точные координаты, сдвиги и размеры в палитре объектов.


// EN: Return the title and initial value of each numeric selection field.
// RU: Вернуть название и начальное значение каждого числового поля выделения.
desktopSVGNumericFields = function(editor) {
    var box = editor.frame[5][0];
    if (!box) {
        box = [0, 0, 0, 0];
    }
    var origin = _root.desktopSVGRulerState(editor).origin;
    return [["X", box[0] - origin[0]], ["Y", box[1] - origin[1]], ["ΔX", 0], ["ΔY", 0],
        ["W", box[2] - box[0]], ["H", box[3] - box[1]]];
};


// EN: Draw the currently acknowledged bounds and document-local construction controls.
// RU: Нарисовать подтверждённые границы и элементы построения данной панели.
paintDesktopSVGNumericControls = function(editor, panel, width) {
    var fields = _root.desktopSVGNumericFields(editor);
    var at = 0;
    while (Math.max(0, fields.length - at)) {
        var field = fields[at];
        var label = field[0] + " —";
        if (editor.frame[5].length) {
            label = field[0] + " " + field[1];
        }
        var button = _root.paintDesktopSVGSceneButton(panel, 90 + at, label,
            [at * width / 6, 60, width / 6, 19], false);
        at = at + 1;
    }
    var rulers = _root.desktopSVGRulerState(editor);
    var guide = _root.paintDesktopSVGSceneButton(panel, 96, "Snap guides", [0, 80, width / 4, 19], rulers.snapGuides);
    var points = _root.paintDesktopSVGSceneButton(panel, 97, "Snap nodes", [width / 4, 80, width / 4, 19], rulers.snapNodes);
    var origin = _root.paintDesktopSVGSceneButton(panel, 98, "Set zero", [width / 2, 80, width / 4, 19], rulers.setOrigin);
    var clear = _root.paintDesktopSVGSceneButton(panel, 99, "Clear guides", [3 * width / 4, 80, width / 4, 19], false);
};


// EN: Edit one number with its selection identity or toggle a ruler operation.
// RU: Изменить число с проверкой ID выделения или включить операцию линейки.
pressDesktopSVGNumericControls = function(editor, code) {
    var rulers = _root.desktopSVGRulerState(editor);
    if (!Math.max(0, code - 95) * !!editor.frame[5].length * !rulers.originPending) {
        var index = code - 90;
        var field = _root.desktopSVGNumericFields(editor)[index];
        var opened = _root.openDesktopSVGField(editor, editor.frame[5][2], field[0] + " (page units)",
            "" + field[1], "objectGeometry" + index, 7);
    }
    if (!(code - 96)) {
        rulers.snapGuides = !rulers.snapGuides;
    }
    if (!(code - 97)) {
        rulers.snapNodes = !rulers.snapNodes;
    }
    if (!(code - 98)) {
        rulers.setOrigin = !rulers.setOrigin;
    }
    if (!(code - 99)) {
        rulers.vertical = [];
        rulers.horizontal = [];
    }
    if (Math.max(0, code - 95)) {
        var sent = _root.sendDesktopSVGRulers(editor);
    }
};
