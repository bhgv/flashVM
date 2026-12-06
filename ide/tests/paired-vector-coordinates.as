// Copyright (c) 2026 bhgv
// EN: Drive pane rulers, exact fields and snap switches through the paired owner.
// RU: Проверить линейки, числовые поля и привязку через владельца парной панели.

vectorControlsStockStep = vectorAuthoringStep; // Existing bounds and queue checks / штатные проверки рамок и очереди.
vectorAuthoringSteps = [
    ["tool", 18], ["point", 1, 150, 150, 2, false], ["point", 3, 150, 150, 2, false],
    ["bounds", "100,100,250,200"], ["zero"], ["guide", 0, 500], ["guide", 1, 280]
]; // Ordered synthetic interaction / упорядоченные тестовые действия.
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["number", 90, "80"], ["bounds", "130,100,280,200"],
    ["number", 91, "50"], ["number", 92, "-10"], ["number", 93, "10"],
    ["number", 94, "200"], ["number", 95, "150"], ["bounds", "120,120,320,270"]
]);
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["snap", 96], ["point", 1, 160, 160, 14, false], ["point", 3, 338, 168, 14, false],
    ["bounds", "300,130,500,280"], ["snap", 96], ["snap", 97]
], [
    ["point", 1, 390, 220, 20, false], ["point", 3, 438, 348, 20, false], ["bounds", "350,260,550,410"]
]);
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["snap", 97], ["zeroAt", 498, 278], ["origin", "498,278"],
    ["snap", 96], ["zeroAt", 498, 278], ["origin", "500,280"]
], [
    ["snap", 96], ["snap", 97], ["zeroAt", 568, 192], ["origin", "570,190"]
]);


// EN: Offer one pointer transition in pixels relative to the rendered paper.
// RU: Передать событие указателя в пикселях относительно листа.
vectorControlRulerPointer = function(editor, phase, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    var mapped = editor.paper.localToGlobal(point);
    desktopPointerPane = editor.pane;
    var offered = _root.routeDesktopSVGRulerPointer(2, 1, phase, point.x, point.y);
};


// EN: Project test page coordinates into the current camera's paper pixels.
// RU: Перевести тестовые координаты листа в пиксели текущей камеры.
vectorControlPagePoint = function(editor, x, y) {
    var view = _root.desktopSVGRulerLayout(editor);
    return [(x - view[3]) * view[2], (y - view[4]) * view[2]];
};


// EN: Submit the requested UI operation, leaving the observer to verify its reply.
// RU: Отправить операцию интерфейса и проверить её ответ в следующем событии.
vectorAuthoringStep = function(editor, step) {
    var op = step[0];
    var good = true;
    if (!op.indexOf("zeroAt")) {
        var armed = _root.pressDesktopSVGPropertyBar(editor, 98);
        var pixel = _root.vectorControlPagePoint(editor, step[1], step[2]);
        var zero = _root.vectorControlRulerPointer(editor, 2, pixel[0], pixel[1]);
        desktopSVGRelease = false;
        op = "handled";
    }
    if (!op.indexOf("zero")) {
        var corner = _root.vectorControlRulerPointer(editor, 2, 0 - 8, 0 - 8);
        var pixel = _root.vectorControlPagePoint(editor, 50, 60);
        var zero = _root.vectorControlRulerPointer(editor, 2, pixel[0], pixel[1]);
        desktopSVGRelease = false;
    } else {
        if (!op.indexOf("guide")) {
            var axis = step[1];
            var start = _root.vectorControlRulerPointer(editor, 2, 20 * axis - 8 * !axis, 20 * !axis - 8 * axis);
            var pixel = _root.vectorControlPagePoint(editor, step[2], step[2]);
            var offset = pixel[axis];
            var finish = _root.vectorControlRulerPointer(editor, 3, offset * !axis + 30 * axis, offset * axis + 30 * !axis);
        } else {
            if (!op.indexOf("number")) {
                var field = _root.pressDesktopSVGNumericControls(editor, step[1]);
                var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, step[2], false);
                var submitted = _root.handleDesktopSVGIdKey(editor, 1, 13, 1, "", false);
            } else {
                if (!op.indexOf("snap")) {
                    var setting = _root.pressDesktopSVGNumericControls(editor, step[1]);
                } else {
                    if (op.indexOf("handled")) {
                        good = _root.vectorControlsStockStep(editor, step);
                    }
                }
            }
        }
    }
    return good;
};
