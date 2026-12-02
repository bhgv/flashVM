// Copyright (c) 2026 bhgv
// EN: Verify the affected source, scalar selection and rendered diagnostic.
// RU: Проверить исходник, символьное выделение и видимое сообщение.


// EN: Inspect the staged pane while the diagnostic wire record owns its context.
// RU: Проверить подготовленное окно, пока активна запись диагностики.
function checkBuildErrorLocation() {
    var pane = desktopMirrorSource;
    var title = pane.caption.text;
    var first = ("0x" + desktopWire.substr(53, 8)) * 1;
    var last = ("0x" + desktopWire.substr(61, 8)) * 1;
    var note = desktopWire.substr(69);
    var width = last - first;
    var line = !desktopWire.substr(45, 8).indexOf("00000012");
    // Two lines of context include Cyrillic and a non-BMP character.
    // Две строки контекста содержат кириллицу и символ вне BMP.
    var start = 21;
    var limbo = !title.indexOf("/source.b") * !(first - start - 14);
    var action = !title.indexOf("/source.as2") * !(first - start - 2 - 11);
    var include = !title.indexOf("/nested/broken.m") * !(first - start - 12);
    var syntax = ((limbo + include) * (note.indexOf("expected") + 1)
        + action * (note.indexOf("unexpected symbol") + 1)) * !(width - 1);
    var semantic = !title.indexOf("/semantic.m") * !(first - start)
        * !(width - 34) * (note.indexOf("missing_identifier") + 1);
    var label = pane.compileError.message.text;
    buildErrorObserved = line * (syntax + semantic) * !label.indexOf("Line 18  " + note)
        * !(first - pane._desktopAnchor) * !(last - pane._desktopCaret);
    buildErrorSlot = ("0x" + desktopWire.substr(37, 8)) * 1;
}
