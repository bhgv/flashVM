// Copyright (c) 2026 bhgv
// EN: Exercise both locales in the resident production AS2 IDE help window.
// RU: Проверить обе локали в штатном окне справки AS2 IDE.
globalHelpStockTurn = onTerminalEvent;
globalHelpDone = false;


// EN: Submit the actual Find field and follow the exact global result.
// RU: Отправить штатное поле поиска и перейти по точному результату.
globalHelpQueryProbe = function(note, ru, phrase, target) {
    var locale = ["en", "ru"][ru];
    var switched = _root.followDesktopReference(note, [0, 0, "global/" + locale + "/index.md", false]);
    var painted = _root.paintDesktopReference(note);
    var compact = _root.desktopReferenceMatches("as2", ru, phrase, 80);
    var opened = _root.openDesktopReferenceSearch(note);
    while (note.reference.query.length) {
        var erased = _root.handleDesktopReferenceKey(1, 8, 1, "", false);
    }
    var typed = _root.handleDesktopReferenceKey(4, 0, 1, phrase, false);
    var submitted = _root.handleDesktopReferenceKey(1, 13, 1, "", false);
    var result = note.reference.history[note.reference.index][1];
    var found = !!(result.indexOf(target) + 1);
    var followed = _root.followDesktopReference(note, [0, 0, target, false]);
    var page = note.reference.history[note.reference.index][1];
    return !compact.length * typed * submitted * found * !!(page.toLowerCase().indexOf(phrase.toLowerCase()) + 1);
};


// EN: Run after the real paired editor has opened and publish test evidence.
// RU: Запустить после открытия настоящего парного редактора и вывести результат.
onTerminalEvent = function() {
    var delay = _root.globalHelpStockTurn();
    var editor = desktopEditors[1];
    if (desktopReady * !!editor.frame * !globalHelpDone) {
        globalHelpDone = true;
        var format = _root.desktopCodeBuiltinEntry(editor.language, "TextFormat");
        var opened = _root.showDesktopCodeHelp(editor, format);
        var note = editor.helpNote;
        var english = _root.globalHelpQueryProbe(note, 0, "the test applications were run",
            "global/en/flashVM-external-zlib-upstream-doc-crc-doc-1-0-pdf-ce41eb44e0494589.md");
        var russian = _root.globalHelpQueryProbe(note, 1, "Расширенный структурный парсер",
            "global/ru/fir-v1-README-md-9b81d853f3acce9b.md");
        if (english * russian) {
            var passed = trace("PASS AS2 global help: EN PDF and RU FIR full-text UI search");
        } else {
            var failed = trace("AS2 global help failed: " + english + "," + russian);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
    return delay;
};
