// Copyright (c) 2026 bhgv
// EN: Exercise off-center grabs, cancelled movement and overlapping rotation handles.
// RU: Проверить захват за край, возврат к началу и перекрытие ручек вращения.

pivotStockStep = vectorAuthoringStep; // EN/RU: Prior test dispatcher / исходный диспетчер теста.
vectorAuthoringSteps = [
    ["tool", 18], ["point", 1, 120, 120, 4, false], ["point", 3, 120, 120, 4, false],
    ["center", "150,130", false], ["point", 1, 128, 125, 50, false],
    ["point", 2, 144, 145, 50, false], ["matrix", 100, 0, 100, 16, 20]
];
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["point", 3, 128, 125, 4, false], ["rev", 0], ["point", 1, 200, 160, 4, false],
    ["point", 2, 225, 175, 4, false], ["matrix", 125, 0, 125, 0 - 25, 0 - 25],
    ["point", 3, 200, 160, 4, false], ["rev", 0]
], [
    ["point", 1, 153, 132, 14, false],
    ["point", 2, 223, 212, 14, false], ["center", "220,210", true]
]);
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["point", 2, 153, 132, 14, false], ["center", "150,130", true],
    ["point", 3, 153, 132, 14, false], ["rev", 0], ["point", 1, 150, 130, 14, false],
    ["point", 3, 150, 88, 14, false], ["center", "150,88", true]
], [
    ["point", 1, 166, 88, 14, false], ["point", 2, 164, 96, 14, false],
    ["matrix", 87, 50, 87], ["point", 3, 150, 104, 14, false],
    ["center", "150,88", false], ["bounds", "78,38,138,138"], ["rev", 2]
]);


// EN: Check center coordinates and editing state in the acknowledged editor frame.
// Delegate ordinary commands to the existing test and report the first mismatch.
// RU: Проверить координаты центра и режим в подтверждённом кадре редактора.
// Передать обычные команды штатному тесту и записать первое расхождение.
vectorAuthoringStep = function(editor, step) {
    var good = true;
    if (!step[0].indexOf("center")) {
        var current = editor.frame[5];
        var point = current[5].join(",");
        good = !(point.length - step[1].length) * !point.indexOf(step[1]) * !(!!current[6] - step[2]);
        if (!good) {
            vectorAuthoringFailure = true;
            var message = "Rotation center " + point + ", expected " + step[1] + ", step " + vectorAuthoringAt;
            var task = _root.writeVectorAuthoringFailure(message);
            var done = task.onDone(function(result) {
                desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            });
        }
    } else {
        if (!step[0].indexOf("matrix")) {
            var painted = editor.painted[editor.frame[5][2]];
            var matrix = painted.clip.transform.matrix;
            good = !!painted.clip.svgDragBase * !(Math.round(100 * matrix.a) - step[1]) *
                !(Math.round(100 * matrix.b) - step[2]) * !(Math.round(100 * matrix.d) - step[3]);
            if (step.length - 4) {
                good = good * !(Math.round(matrix.tx) - step[4]) * !(Math.round(matrix.ty) - step[5]);
            }
            if (!good) {
                vectorAuthoringFailure = true;
                var task = _root.writeVectorAuthoringFailure("Unexpected live matrix at step " + vectorAuthoringAt);
                var done = task.onDone(function(result) {
                    desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
                });
            }
        } else {
            good = _root.pivotStockStep(editor, step);
        }
    }
    return good;
};
