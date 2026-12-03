// Copyright (c) 2026 bhgv
// EN: Save the scene after native key drags and their history acknowledgements.
// RU: Сохранить сцену после нативных переносов ключей и подтверждения истории.

keyRetimeTestTerminal = onTerminalEvent; // EN/RU: Stock dispatcher / штатный обработчик.
keyRetimeTestState = 0;                  // EN/RU: Save checkpoint / этап сохранения.


// EN: Read the two edited layers and save through the normal editor queue.
// RU: Прочитать два изменённых слоя и сохранить через штатную очередь редактора.
onTerminalEvent = function() {
    var delay = _root.keyRetimeTestTerminal();
    var editor = desktopSVG[1];
    var view = editor.frame[9];
    if (desktopReady * !!editor.frame * !editor.pending * !editor.queue.length) {
        var step = keyRetimeTestState;
        var actor = view[2][1];
        var backdrop = view[2][0];
        if (!step * !(editor.frame[6] - 7) * !(view[0] - 3) * !view[1] *
            !(actor[2].length - 3) * !actor[2].join(",").indexOf("1,4,10") *
            !(backdrop[2].length - 3) * !backdrop[2].join(",").indexOf("1,3,7")) {
            var queued = _root.queueDesktopEditorKey(83, 1, true, true);
            keyRetimeTestState = 1;
        }
        if (!(step - 1) * !(editor.base - editor.saved) * !(editor.frame[6] - editor.synced) * !desktopOutgoing) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            keyRetimeTestState = 2;
            delay = 0;
        }
    }
    return delay;
};
