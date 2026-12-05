// Copyright (c) 2026 bhgv
// EN: Drive Save As after the real paired browser appears.
// RU: Запустить сохранение после появления штатного файлового диалога.


// EN: Enter the basename only after the actual workspace picker is ready.
// RU: Ввести только имя после готовности штатного файлового диалога.
desktopStockTerminal = onTerminalEvent; // Original paired owner callback / штатный обработчик пары.
onTerminalEvent = function() {
    var delay = _root.desktopStockTerminal();
    if (!(desktopPhase - 4) * !!desktopFileDialog * !desktopFileDialog.loading) {
        desktopPhase = 6;
        var name = _root.handleDesktopFileKey(4, 0, 0, "paired-output.txt", false);
        var saved = _root.handleDesktopFileKey(1, 13, 1, "", false);
        delay = 0;
    }
    return delay;
};
