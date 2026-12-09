// Copyright (c) 2026 bhgv
// EN: Check the published failure marker on the opened Limbo script.
// RU: Проверить отметку ошибки в открытом скрипте Limbo.


// EN: Inspect the staged diagnostic and its owning editor clip.
// RU: Проверить готовящееся сообщение и клип редактора, которому оно принадлежит.
function checkScriptDiagnostic() {
    var pane = desktopMirrorSource;
    var mark = pane._desktopCompileMark;
    var note = mark[4];
    var line = ("0x" + desktopWire.substr(45, 8)) * 1;
    var first = mark[2];
    var last = mark[3];
    var runtime = pane.caption.text.indexOf("/failure.bs") == 0 && line == 3 &&
        note.indexOf("script stopped here") >= 0 && first == 23 && last == 50;
    var compile = pane.caption.text.indexOf("/syntax.bs") == 0 && line == 2 &&
        note.indexOf("expected") >= 0 && first == 17 && last == 18;
    scriptMarked = runtime || compile;
    scriptEditor = ("0x" + desktopWire.substr(37, 8)) * 1;
}


// EN/RU: Check the regular source pane and its selected language / Окно и язык исходника.
function checkShellEdit() {
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var metadata = desktopStagedEditors[slot];
        var pane = desktopStagedEditorClips[slot];
        if (!!metadata * !!pane * !pane.caption.text.indexOf("/src/main file.as2") * metadata[3] *
            !metadata[4].indexOf("as") * (pane.body.text.indexOf("var message") + 1)) {
            scriptMarked = true;
            scriptEditor = slot;
        }
        slot = slot + 1;
    }
}
