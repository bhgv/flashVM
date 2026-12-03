// Copyright (c) 2026 bhgv
// EN: Save only after the actual SDL menu command reaches its document and source owners.
// RU: Сохранить только после доставки команды меню SDL владельцам документа и исходника.

clipInputCode = true; // EN/RU: Require the code window / ожидать окно кода.
vectorAuthoringSteps = [];
clipInputSave = onTerminalEvent; // EN/RU: Standard save observer / штатная проверка записи.


// EN: Let the normal desktop process input until an SDL command is acknowledged.
// RU: Обрабатывать штатный ввод рабочего стола до подтверждения команды SDL.
onTerminalEvent = function() {
    var editor = desktopSVG[1];
    var draft = editor.clipDrafts[1];
    var entry = editor.frame[9][3][0];
    var delay = 0;
    if (!!entry[3] * (!clipInputCode + !!draft.frame)) {
        delay = _root.clipInputSave();
    } else {
        delay = _root.vectorAuthoringTerminal();
    }
    return delay;
};
