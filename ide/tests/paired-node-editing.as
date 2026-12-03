// Copyright (c) 2026 bhgv
// EN: Drive the paired editor's node gestures and observe acknowledged revisions.
// RU: Выполнить жесты узлов в парной IDE и проверить подтверждённые ревизии.

nodeEditingTerminal = onTerminalEvent; // EN/RU: Production dispatcher / штатный диспетчер.
nodeEditingStep = 0;                    // EN/RU: Next queued step / следующий шаг.
nodeEditingSaving = false;              // EN/RU: Pending file save / ожидаемая запись файла.
nodeEditingReopen = false;               // EN/RU: Reopened input / повторно открытый файл.

// EN/RU: Ordered tool, pointer and observation commands / Упорядоченные команды и проверки.
nodeEditingCommands = [
    ["tool", 19],
    ["point", 1, 300, 200], ["point", 3, 300, 200],
    ["point", 1, 300, 200], ["point", 3, 300, 200],
    ["tool", 31]
];
nodeEditingCommands = nodeEditingCommands.concat([
    ["point", 1, 400, 200], ["point", 2, 300, 300],
    ["expect", 1, "300,300,300,140"], ["point", 3, 300, 300],
    ["point", 1, 300, 200], ["point", 3, 300, 200],
    ["tool", 32]
], [
    ["point", 1, 300, 300], ["point", 2, 380, 260],
    ["expect", 3, "380,260,220,140"], ["point", 3, 380, 260],
    ["point", 1, 380, 260], ["point", 3, 1000, 260], ["expect", 4, ""]
], [
    ["tool", 5], ["tool", 6], ["expect", 6, ""],
    ["point", 1, 500, 260], ["point", 3, 500, 260],
    ["point", 1, 500, 260], ["point", 3, 500, 260]
], [
    ["tool", 26],
    ["point", 1, 840, 380], ["point", 3, 840, 380],
    ["point", 1, 840, 380], ["point", 3, 840, 380],
    ["tool", 26], ["expect", 8, ""]
]);
nodeEditingReopened = [
    ["tool", 19],
    ["point", 1, 300, 200], ["point", 3, 300, 200],
    ["point", 1, 220, 140], ["point", 2, 210, 200],
    ["expect", 0, "210,200,390,200"], ["point", 3, 210, 200], ["expect", 1, ""]
];


// EN: Advance one normal editor command only when no earlier work is pending.
// Close the paired session on a failed observation or an acknowledged save.
// RU: Выполнить одну штатную команду после предыдущих. Завершить сессию
// после ошибки проверки или подтверждённого сохранения.
onTerminalEvent = function() {
    var delay = _root.nodeEditingTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.pending * !editor.queue.length * !desktopOutgoing) {
        var commands = nodeEditingCommands;
        if (nodeEditingReopen) {
            commands = nodeEditingReopened;
        }
        var step = commands[nodeEditingStep];
        var stop = false;
        if (step) {
            nodeEditingStep = nodeEditingStep + 1;
            var op = step[0];
            if (!op.indexOf("tool")) {
                var tool = _root.queueDesktopSVGTool(editor, step[1], 0, 0);
            }
            if (!op.indexOf("point")) {
                var pointer = _root.desktopSVGGestureInput(editor, step[1], [true, step[2], step[3], 1]);
            }
            if (!op.indexOf("expect")) {
                var marks = editor.frame[7][1];
                var coordinates = "";
                if (marks) {
                    coordinates = marks.join(",");
                }
                stop = !!(editor.frame[6] - step[1]) + !!coordinates.indexOf(step[2]) +
                    !!(coordinates.length - step[2].length);
                if (stop) {
                    trace("FAIL node editing step " + nodeEditingStep + ": revision " +
                        editor.frame[6] + ", markers " + coordinates);
                }
                delay = 0;
            }
        } else {
            if (!nodeEditingSaving) {
                var focus = _root.focusDesktopSVG(editor);
                var saved = _root.queueDesktopEditorKey(83, 1, true, true);
                nodeEditingSaving = true;
                delay = 0;
            } else {
                stop = !(editor.frame[6] - editor.synced) * !(editor.base - editor.saved);
            }
        }
        if (stop) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            delay = 0;
        }
    }
    return delay;
};
