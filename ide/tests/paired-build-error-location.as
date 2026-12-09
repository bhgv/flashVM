// Copyright (c) 2026 bhgv
// EN: Verify the affected source, scalar selection and rendered diagnostic.
// RU: Проверить исходник, символьное выделение и видимое сообщение.


// EN: Inspect the staged pane while the diagnostic wire record owns its context.
// RU: Проверить подготовленное окно, пока активна запись диагностики.
function checkBuildErrorLocation() {
    var pane = desktopMirrorSource;
    var title = pane.caption.text;
    var mark = pane._desktopCompileMark;
    var first = mark[2];
    var last = mark[3];
    var note = mark[4];
    var width = last - first;
    var line = !desktopWire.substr(45, 8).indexOf("00000012");
    // Two lines of context include Cyrillic and a non-BMP character.
    // Две строки контекста содержат кириллицу и символ вне BMP.
    var start = 21;
    var module = 46;
    var limbo = title.indexOf("/source.b") == 0 && first == module + 13 * 6 + start + 14;
    var action = title.indexOf("/source.as2") == 0 && first == 15 * 7 + start + 2 + 11;
    var include = title.indexOf("/nested/broken.m") == 0 && first == 15 * 6 + start + 12;
    var syntax = width == 1 && (((limbo || include) && note.indexOf("expected") >= 0) ||
        (action && note.indexOf("unexpected symbol") >= 0));
    var semantic = title.indexOf("/semantic.m") == 0 && first == 16 + 14 * 6 + start &&
        width == 34 && note.indexOf("missing_identifier") >= 0;
    buildErrorObserved = line && (syntax || semantic);
    buildErrorSlot = ("0x" + desktopWire.substr(37, 8)) * 1;
    buildErrorNote = note;
}
