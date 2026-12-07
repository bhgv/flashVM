// Copyright (c) 2026 bhgv
// EN: Observe committed MDI geometry and document replies before requesting the next SDL event.
// RU: Дождаться геометрии MDI и ответов редактора перед следующим событием SDL.

mdiStep = 0; // EN/RU: Last submitted SDL step / последний отправленный шаг SDL.
mdiStockTerminal = onTerminalEvent; // EN/RU: Original dispatcher / штатный обработчик.


// EN: Deliver an ASCII command in the session workspace. The SDL fixture reads the completed command.
// RU: Записать ASCII-команду в рабочую папку. Тест SDL читает готовую команду.
asinc function writeMdiCommand(step, content) {
    var file = vfs.open("mdi-step-" + step + ".txt", "wx");
    var bytes = [];
    var index = 0;
    while (Math.max(0, content.length - index)) {
        var copied = bytes.push(content.charCodeAt(index));
        index = index + 1;
    }
    var sent = file.write(bytes);
    var closed = file.close();
    return sent;
}


// EN: Translate a click on a current clip or send a command without coordinates.
// RU: Перевести щелчок по текущему клипу или отправить команду без координат.
sendMdiCommand = function(action, clip, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    if (clip) {
        var mapped = clip.localToGlobal(point);
    }
    mdiStep = mdiStep + 1;
    var request = _root.writeMdiCommand(mdiStep, action + " " + Math.round(point.x) + " " +
        Math.round(point.y) + "\n");
};


// EN: Edit both independent panes, join them to the MDI group and resize the outer window.
// RU: Отредактировать два окна, собрать их в группу MDI и изменить внешний размер.
advanceMdiSetup = function(step, first, second) {
    var firstRoot = first.pane._parent;
    var secondRoot = second.pane._parent;
    if (!step * !(desktopEditorActive - 1) * !!first.frame * !!second.pane) {
        var sent = _root.sendMdiCommand(1, false, 0, 0);
    }
    if (!(step - 1) * !(desktopEditorActive - 1) * !first.frame[2].indexOf("Первый")) {
        var sent = _root.sendMdiCommand(3, false, 0, 0);
    }
    var card = desktopFront.getInstanceAtDepth(3).item23;
    if (!(step - 2) * !!firstRoot.item30 * !!card) {
        var sent = _root.sendMdiCommand(5, card, 20, 12);
    }
    if (!(step - 3) * !(desktopEditorActive - 4) * !!second.frame) {
        var sent = _root.sendMdiCommand(2, false, 0, 0);
    }
    if (!(step - 4) * !(desktopEditorActive - 4) * !second.frame[2].indexOf("Второй")) {
        var sent = _root.sendMdiCommand(3, false, 0, 0);
    }
    if (!(step - 5) * !!secondRoot.item30 * !!secondRoot.item33) {
        var sent = _root.sendMdiCommand(4, false, 0, 0);
    }
    if (!(step - 6) * !(desktopFrontWidth - 860) * !(desktopFrontHeight - 620) * !desktopResizePending) {
        var sent = _root.sendMdiCommand(5, secondRoot.item30, 12, 12);
    }
};


// EN: Submit a filename only after the actual paired Save dialog has finished loading.
// RU: Ввести имя файла после загрузки штатного диалога сохранения.
advanceMdiFirst = function(step, first, second) {
    var dialog = desktopFileDialog;
    if (!(step - 7) * !(desktopEditorActive - 1)) {
        var sent = _root.sendMdiCommand(6, false, 0, 0);
    }
    if (!(step - 8) * !first.frame[2].indexOf("1-Первый")) {
        var sent = _root.sendMdiCommand(8, false, 0, 0);
    }
    if (!(step - 9) * !!dialog * !!dialog.save * !dialog.loading) {
        var sent = _root.sendMdiCommand(9, false, 0, 0);
    }
    if (!(step - 10) * !dialog * !desktopField * !first.path.indexOf("/paired-first.txt")) {
        var sent = _root.sendMdiCommand(5, first.pane._parent.item33, 12, 12);
    }
    if (!(step - 11) * !(desktopEditorActive - 4)) {
        var sent = _root.sendMdiCommand(7, false, 0, 0);
    }
    if (!(step - 12) * !second.frame[2].indexOf("2-Второй")) {
        var sent = _root.sendMdiCommand(11, false, 0, 0);
    }
};


// EN: Save the detached document, regroup it and leave the first tab visible on orderly shutdown.
// RU: Сохранить отделённый документ, вернуть его в группу и выйти с открытой первой вкладкой.
advanceMdiSecond = function(step, second) {
    var dialog = desktopFileDialog;
    var root = second.pane._parent;
    if (!(step - 13) * !(desktopEditorActive - 4) * !root.item33) {
        var sent = _root.sendMdiCommand(8, false, 0, 0);
    }
    if (!(step - 14) * !!dialog * !!dialog.save * !dialog.loading) {
        var sent = _root.sendMdiCommand(10, false, 0, 0);
    }
    if (!(step - 15) * !dialog * !desktopField * !second.path.indexOf("/paired-second.txt")) {
        var sent = _root.sendMdiCommand(3, false, 0, 0);
    }
    if (!(step - 16) * !!root.item30 * !!root.item33) {
        var sent = _root.sendMdiCommand(5, root.item30, 12, 12);
    }
    if (!(step - 17) * !(desktopEditorActive - 1)) {
        trace("PASS MDI saved both owners and returned to the first tab");
        var sent = _root.sendMdiCommand(12, false, 0, 0);
    }
};


// EN: Run one observer stage after the stock owner processes queued input and replies.
// RU: Выполнить один этап проверки после штатной обработки ввода и ответов.
onTerminalEvent = function() {
    var delay = _root.mdiStockTerminal();
    var first = desktopEditors[1];
    var second = desktopEditors[4];
    var step = mdiStep;
    if (desktopReady * !!first * !!second) {
        if (Math.max(0, 7 - step)) {
            var checked = _root.advanceMdiSetup(step, first, second);
        } else {
            if (Math.max(0, 13 - step)) {
                var checked = _root.advanceMdiFirst(step, first, second);
            } else {
                var checked = _root.advanceMdiSecond(step, second);
            }
        }
    }
    if (Math.max(0, 18 - mdiStep)) {
        delay = 15;
    }
    return delay;
};
