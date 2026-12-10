// Copyright (c) 2026 bhgv
// EN: Exercise real unsaved editor input and both close paths after a worker stops.
// RU: Проверить ввод в черновике и оба пути закрытия после остановки потока.

editorCloseStep = 0;
editorCloseDeadline = getTimer() + 12000;


// EN: Drive the paired editor and its ordinary close confirmations, without saving a file.
// RU: Пройти ввод и штатные подтверждения закрытия в парной IDE без сохранения файла.
observeEditorClose = function() {
    var editor = desktopEditors[desktopEditorActive];
    var dialog = _root.desktopLayer(desktopFront, 5).item55;
    if (editorCloseStep == 0 && desktopReady && !desktopOpen) {
        editorCloseStep = 1;
        var welcome = _root.dismissDesktopWelcome();
        var created = desktopChromeCommands.push([1, 28, ""]);
    }
    if (editorCloseStep == 1 && editor.frame && editor.task && editor.language == "limbo" && !editor.path) {
        editorCloseStep = 2;
        var typed = _root.dispatchDesktopFocusedKey(4, 0, 0, "i", false);
    }
    if (editorCloseStep == 2 && editor.frame[2] == "i" && editor.codePopup.prefix[0] == "i" && editor.task) {
        editorCloseStep = 3;
        var typed = _root.dispatchDesktopFocusedKey(4, 0, 0, "n", false);
    }
    if (editorCloseStep == 3 && editor.frame[2] == "in" && editor.codePopup.prefix[0] == "in" &&
        editor.task && desktopReady && !desktopOpen && !desktopOutgoing) {
        editorCloseStep = 4;
        var send = editor.send;
        editor.send = function(message) {
            if (message[1] == "freeze") {
                var stopped = editor.task.cancel();
            } else {
                var sent = send(message);
            }
        };
        var close = _root.queueDesktopEditorKey(87, 1, true, true);
    }
    if (editorCloseStep == 4 && !editor.task && dialog && desktopReady && !desktopEditorBarrier) {
        editorCloseStep = 5;
        var cancel = _root.queueDesktopEditorKey(27, 1, false, false);
    }
    if (editorCloseStep == 5 && !dialog && editor.frame[2] == "in" &&
        desktopReady && !desktopOpen && !desktopOutgoing) {
        editorCloseStep = 6;
        // EN/RU: Window manager close request / Запрос на закрытие системного окна.
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
    if (editorCloseStep == 6 && dialog && editor.frame[2] == "in" && !desktopEditorBarrier && desktopReady) {
        editorCloseStep = 7;
        trace("PASS Limbo prefixes and dirty close after the editor worker stopped");
        var quit = desktopChromeCommands.push([1, 7, ""]);
    }
    if (editorCloseStep < 7 && getTimer() > editorCloseDeadline) {
        trace("FAIL editor close step " + editorCloseStep + " task=" + !!editor.task +
            " dialog=" + !!dialog + " barrier=" + !!desktopEditorBarrier + " text=" + editor.frame[2]);
        editorCloseStep = 7;
        var quit = desktopChromeCommands.push([1, 7, ""]);
    }
    if (editorCloseStep < 7) {
        var timer = setTimeout(_root.observeEditorClose, 45);
    }
};
editorCloseTimer = setTimeout(_root.observeEditorClose, 45);
