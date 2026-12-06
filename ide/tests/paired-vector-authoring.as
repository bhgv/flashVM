// Copyright (c) 2026 bhgv
// EN: Drive editing commands through a real SVG pane and its file owner.
// RU: Выполнить правки в штатной панели SVG и её файловом потоке.

vectorAuthoringTerminal = onTerminalEvent; // EN/RU: Stock dispatcher / штатный диспетчер.
vectorAuthoringAt = 0;                    // EN/RU: Next queued edit / следующая правка.
vectorAuthoringSaved = false;             // EN/RU: Save issued / запись запрошена.
vectorAuthoringExported = false;          // EN/RU: Export issued / экспорт запрошен.
vectorAuthoringFailure = false;           // EN/RU: Failed observation / ошибка проверки.

vectorAuthoringSteps = [
    ["tool", 18],
    ["point", 1, 80, 80, 1, false],
    ["point", 2, 365, 270, 1, false],
    ["point", 3, 365, 270, 1, false],
    ["bounds", "100,100,350,260"],
    ["scene", "align", 3],
    ["bounds", "100,100,350,220"]
];
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["point", 1, 150, 160, 1, false],
    ["point", 3, 170, 180, 1, false],
    ["bounds", "120,120,370,240"],
    ["scene", "boolean", 2],
    ["bounds", "240,120,270,220"],
    ["tool", 5],
    ["point", 1, 100, 100, 1, false],
    ["point", 3, 380, 250, 1, false]
], [
    ["scene", "boolean", 1],
    ["bounds", "120,120,240,220"],
    ["tool", 5],
    ["point", 1, 100, 100, 1, false],
    ["point", 3, 380, 250, 1, false],
    ["scene", "boolean", 0]
], [
    ["style"],
    ["tool", 34],
    ["point", 1, 410, 290, 1, false],
    ["point", 3, 445, 265, 1, false]
], [
    ["point", 1, 495, 305, 1, false],
    ["point", 3, 525, 320, 1, false],
    ["tool", 17],
    ["tool", 19],
    ["point", 1, 410, 290, 1, false],
    ["point", 3, 410, 290, 1, false],
    ["point", 1, 410, 290, 1, false],
    ["point", 3, 410, 290, 1, false]
], [
    ["point", 1, 495, 305, 1, true],
    ["point", 3, 495, 305, 1, true],
    ["tool", 27],
    ["scene", "keyShape", 0],
    ["scene", "layerLock", 0],
    ["tool", 2],
    ["point", 1, 40, 350, 1, false],
    ["point", 3, 110, 420, 1, false]
], [
    ["rev", 12],
    ["scene", "symbolEdit", 1],
    ["tool", 18],
    ["point", 1, 30, 30, 1, false],
    ["point", 3, 42, 39, 1, false],
    ["rev", 13],
    ["scene", "symbolEdit", 1],
    ["scene", "seek", 3]
], [
    ["morph"]
]);
vectorAuthoringSteps = vectorAuthoringSteps.concat([
    ["scene", "seek", 5],
    ["point", 1, 640, 210, 1, false],
    ["point", 3, 640, 210, 1, false],
    ["bounds", "610,190,680,235"]
], [
    ["point", 1, 595, 210, 1, false],
    ["point", 3, 595, 210, 1, false],
    ["bounds", "595,170,700,250"],
    ["scene", "seek", 1]
]);


// EN: Write the exact failing observation through the paired VFS.
// RU: Записать причину ошибки через файловый канал пары.
asinc function writeVectorAuthoringFailure(value) {
    var file = vfs.open("failure.txt", "wx");
    var bytes = [];
    var at = 0;
    while (Math.max(0, value.length - at)) {
        var added = bytes.push(value.charCodeAt(at));
        at = at + 1;
    }
    var written = file.write(bytes);
    var done = file.close();
}


// EN: Check the paired pane's acknowledged replies before issuing another edit.
// RU: Проверить подтверждённый ответ панели перед следующей правкой.
vectorAuthoringStep = function(editor, step) {
    var op = step[0];
    var good = true;
    if (!op.indexOf("bounds") + !op.indexOf("origin")) {
        var value = editor.frame[5][0].join(",");
        if (!op.indexOf("origin")) {
            value = _root.desktopSVGRulerState(editor).origin.join(",");
        }
        good = !(value.length - step[1].length) * !value.indexOf(step[1]);
    } else {
        if (!op.indexOf("rev")) {
            good = !(editor.frame[6] - step[1]);
        } else {
            if (!op.indexOf("style")) {
                good = _root.vectorAuthoringVisualStyle(editor);
            } else {
                if (!op.indexOf("morph")) {
                    var names = editor.frame[8];
                    var index = 0;
                    while (Math.max(0, names.length - index) * !!names[index].indexOf("morph")) {
                        index = index + 1;
                    }
                    var plan = editor.plans[editor.frame[2][index]];
                    good = !!plan * !plan[1][0].indexOf("0,590,190,");
                } else {
                    var queued = _root.queueDesktopEditorJob(editor, step, false);
                }
            }
        }
    }
    if (!good) {
        vectorAuthoringFailure = true;
        var message = "Step " + vectorAuthoringAt + " " + step.join(" ") + ", revision " +
            editor.frame[6] + ", bounds " + editor.frame[5][0].join(",") + ", " + editor.frame[9][5];
        var task = _root.writeVectorAuthoringFailure(message);
        var done = task.onDone(function(result) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        });
    }
    return good;
};


// EN: Save and export via their production callbacks after all edits settle.
// RU: Сохранить и экспортировать через штатные обработчики после всех правок.
onTerminalEvent = function() {
    var delay = _root.vectorAuthoringTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.pending * !editor.queue.length * !desktopOutgoing * !vectorAuthoringFailure) {
        var step = vectorAuthoringSteps[vectorAuthoringAt];
        var quit = false;
        if (step) {
            vectorAuthoringAt = vectorAuthoringAt + 1;
            var applied = _root.vectorAuthoringStep(editor, step);
            delay = 0;
        } else {
            if (!vectorAuthoringSaved) {
                var focus = _root.focusDesktopSVG(editor);
                var saving = _root.queueDesktopEditorKey(83, 1, true, true);
                vectorAuthoringSaved = true;
                delay = 0;
            } else {
                if (!(editor.frame[6] - editor.synced) * !(editor.base - editor.saved)) {
                    if (!vectorAuthoringExported) {
                        var exporting = _root.exportDesktopSVGMovie(editor, "artwork.swf");
                        vectorAuthoringExported = true;
                        delay = 0;
                    } else {
                        quit = !editor.sceneExport;
                    }
                }
            }
        }
        if (quit) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            delay = 0;
        }
    }
    // EN: Revisit local worker acknowledgements even if the terminal has no input.
    // RU: Проверить ответы локальных потоков даже при отсутствии ввода терминала.
    return delay + (15 - delay) * !!Math.max(0, 0 - delay);
};
