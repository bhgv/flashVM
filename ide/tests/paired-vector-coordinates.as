// Copyright (c) 2026 bhgv
// EN: Drive pane rulers, exact fields and snap switches through the paired owner.
// RU: Проверить линейки, числовые поля и привязку через владельца парной панели.

vectorControlsStockStep = vectorAuthoringStep; // Existing bounds and queue checks / штатные проверки рамок и очереди.
vectorAuthoringSteps = [
    ["tool", 18], ["point", 1, 150, 150, 2, false], ["point", 3, 150, 150, 2, false],
    ["bounds", "100,100,250,200"], ["zero"], ["origin", "50,60"], ["guide", 0, 500], ["guide", 1, 280]
]; // Ordered synthetic interaction / упорядоченные тестовые действия.
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["number", 90, "80", 9], ["field", 91, false], ["bounds", "130,100,280,200"],
    ["number", 91, "50", 9, true], ["field", 90, false], ["cancelNumber"],
    ["number", 92, "-10"], ["number", 93, "10"]
]);
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["number", 94, "-1"], ["field", 94, true], ["bounds", "120,120,270,220"], ["cancelNumber"],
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


// EN: Enter a geometry value, using the property bar for absolute coordinates and dimensions.
// RU: Ввести значение геометрии, используя панель свойств для координат и размеров.
vectorControlNumber = function(editor, step) {
    var code = step[1];
    if (!(code - 92) + !(code - 93)) {
        var field = _root.pressDesktopSVGNumericControls(editor, code);
    } else {
        if (!editor.objectIdEdit.inline + !!(editor.objectIdEdit.inline - code)) {
            var field = _root.pressDesktopSVGPropertyBar(editor, code);
        }
    }
    var typed = _root.handleDesktopSVGKey(editor, 4, 0, 0, step[2], false);
    var accept = 13;
    if (step[3]) {
        accept = step[3];
    }
    desktopEditorShift = !!step[4];
    var submitted = _root.handleDesktopSVGKey(editor, 1, accept, 1, "", false);
    desktopEditorShift = false;
};


// EN: Check the active inline field after a Tab or receiver-side validation reply.
// RU: Проверить поле в панели после Tab или ответа проверки на стороне получателя.
vectorControlField = function(editor, step) {
    var entry = editor.objectIdEdit;
    var window = desktopFront.getInstanceAtDepth(21);
    var good = !!entry.inline * !(entry.inline - step[1]) * !(!!entry.error - step[2]) * !window;
    if (!good) {
        vectorAuthoringFailure = true;
        var task = _root.writeVectorAuthoringFailure("Unexpected geometry field at step " + vectorAuthoringAt +
            " " + step.join(" ") + ", active " + entry.inline + ", error " + entry.error);
        var done = task.onDone(function(result) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        });
    }
    return good;
};


// EN: Submit the requested UI operation, leaving the observer to verify its reply.
// RU: Отправить операцию интерфейса и проверить её ответ в следующем событии.
vectorAuthoringStep = function(editor, step) {
    var op = step[0];
    var good = true;
    if (!op.indexOf("field")) {
        good = _root.vectorControlField(editor, step);
        op = "handled";
    }
    if (!op.indexOf("cancelNumber")) {
        var cancelled = _root.handleDesktopSVGKey(editor, 1, 27, 1, "", false);
        op = "handled";
    }
    if (!op.indexOf("zeroAt")) {
        var armed = _root.pressDesktopSVGPropertyBar(editor, 98);
        var pixel = _root.vectorControlPagePoint(editor, step[1], step[2]);
        var zero = _root.vectorControlRulerPointer(editor, 2, pixel[0], pixel[1]);
        desktopSVGRelease = false;
        op = "handled";
    }
    if (!op.indexOf("zero")) {
        var corner = _root.vectorControlRulerPointer(editor, 2, 0 - editor.rulerWidth / 2, 0 - editor.rulerHeight / 2);
        var pixel = _root.vectorControlPagePoint(editor, 50, 60);
        var zero = _root.vectorControlRulerPointer(editor, 2, pixel[0], pixel[1]);
        desktopSVGRelease = false;
    } else {
        if (!op.indexOf("guide")) {
            var axis = step[1];
            var start = _root.vectorControlRulerPointer(editor, 2,
                20 * axis - editor.rulerWidth / 2 * !axis,
                20 * !axis - editor.rulerHeight / 2 * axis);
            var pixel = _root.vectorControlPagePoint(editor, step[2], step[2]);
            var offset = pixel[axis];
            var finish = _root.vectorControlRulerPointer(editor, 3, offset * !axis + 30 * axis, offset * axis + 30 * !axis);
        } else {
            if (!op.indexOf("number")) {
                var accepted = _root.vectorControlNumber(editor, step);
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
