// Copyright (c) 2026 bhgv
// EN: Check the published failure marker on the opened Limbo script.
// RU: Проверить отметку ошибки в открытом скрипте Limbo.


// EN: Inspect the staged diagnostic and its owning editor clip.
// RU: Проверить готовящееся сообщение и клип редактора, которому оно принадлежит.
function checkScriptDiagnostic() {
    var pane = desktopMirrorSource;
    var note = desktopWire.substr(69);
    var line = ("0x" + desktopWire.substr(45, 8)) * 1;
    var first = ("0x" + desktopWire.substr(53, 8)) * 1;
    var last = ("0x" + desktopWire.substr(61, 8)) * 1;
    var message = pane.compileError.message.text;
    var runtime = !pane.caption.text.indexOf("/failure.bs") * !(line - 3)
        * (note.indexOf("script stopped here") + 1) * !(first - 23) * !(last - 50);
    var compile = !pane.caption.text.indexOf("/syntax.bs") * !(line - 2)
        * (note.indexOf("expected") + 1) * !(first - 17) * !(last - 18);
    scriptMarked = (runtime + compile) * !message.indexOf("Line " + line + "  " + note)
        * !(first - pane._desktopAnchor) * !(last - pane._desktopCaret);
    scriptEditor = ("0x" + desktopWire.substr(37, 8)) * 1;
}
