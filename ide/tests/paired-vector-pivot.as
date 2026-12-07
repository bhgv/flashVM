// Copyright (c) 2026 bhgv
// EN: Exercise off-center grabs, cancelled movement and overlapping rotation handles.
// RU: Проверить захват за край, возврат к началу и перекрытие ручек вращения.

pivotStockStep = vectorAuthoringStep; // EN/RU: Prior test dispatcher / исходный диспетчер теста.
vectorAuthoringSteps = [
    ["tool", 18], ["point", 1, 120, 120, 4, false], ["point", 3, 120, 120, 4, false],
    ["center", "150,130", false], ["point", 1, 153, 132, 14, false],
    ["point", 2, 223, 212, 14, false], ["center", "220,210", true]
];
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["point", 2, 153, 132, 14, false], ["center", "150,130", true],
    ["point", 3, 153, 132, 14, false], ["rev", 0], ["point", 1, 150, 130, 14, false],
    ["point", 3, 150, 88, 14, false], ["center", "150,88", true]
], [
    ["point", 1, 166, 88, 14, false], ["point", 3, 150, 104, 14, false],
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
        good = _root.pivotStockStep(editor, step);
    }
    return good;
};
