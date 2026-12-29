// Copyright (c) 2026 bhgv
// EN: Observe rendered pane descriptors in the installed desktop protocol.
// RU: Проверить отрисованные панели в сообщениях штатного протокола IDE.


// EN: Check a pane identity and its text from either encoding of a view item.
// RU: Сверить номер и текст панели для обоих вариантов записи элемента.
function observeDesktopPane(identity, desktopText) {
    if (identity == "00000001") {
        desktopEditor = desktopText.indexOf("Editor 1") + 1;
        desktopChanged = desktopText.indexOf("Яpaired") + 1;
        desktopSaved = desktopText.indexOf("paired-output.txt") + 1;
    }
    if (identity == "00000002") {
        desktopConsole = desktopText.indexOf("Build console") + 1;
    }
    if (identity == "00000003") {
        desktopHelp = desktopText.indexOf("Help") + 1;
    }
    if (identity == "00000004") {
        desktopSecond = desktopText.indexOf("Editor 4") + 1;
    }
    if (identity == "00000039") {
        desktopFilenameField = true;
    }
}


// EN: Read the current item packet after rendering. Batch entries omit the reserved word.
// RU: Разобрать текущий пакет после отрисовки. В пакетных элементах нет резервного слова.
function observeDesktopPanes() {
    var item = desktopWire.substr(37, 8);
    if (item == "00000000") {
        var items = desktopWire.substr(53).split(String.fromCharCode(31));
        var index = 0;
        while (index < items.length) {
            _root.observeDesktopPane(items[index].substr(0, 8), items[index].substr(80));
            index = index + 1;
        }
    } else {
        _root.observeDesktopPane(item, desktopWire.substr(125));
    }
}
