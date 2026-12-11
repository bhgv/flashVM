// Copyright (c) 2026 bhgv
// EN: Admit terminal keyboard events locally, including while DisVM is busy.
// RU: Принимать клавиатуру терминала локально, в том числе при занятом DisVM.


// EN: Select the live terminal only when an ordinary keyboard event belongs to it.
// RU: Найти живой терминал только если клавиатурное событие принадлежит ему.
activeDesktopShell = function() {
    var terminal = desktopTerminals[desktopShellActive];
    if (!!desktopFront.getInstanceAtDepth(7).item57 + !!desktopMenuOpen) {
        terminal = false;
    }
    return terminal;
};


// EN: Preserve input order. Enter and EOF are barriers for key batching since
// each produces one committed pipe request. Return false for workspace shortcuts.
// RU: Сохранить порядок ввода. Enter и EOF разделяют порции клавиш, потому что
// каждый даёт отдельный запрос канала shell. Для команд IDE вернуть false.
handleDesktopShellKey = function(terminal, kind, code, phase, text, control) {
    var handled = true;
    if (kind == 1 && phase && control && code == 86) {
        var pasted = _root.readDesktopClipboard();
        if (pasted) {
            var line = pasted.split("\r").join("").split("\n").join("");
            var queued = _root.queueDesktopEditorJob(terminal, ["key", 0, false, false, line], false);
        }
    } else {
        if (!(kind - 4)) {
            var clean = text.split("\r").join("").split("\n").join("");
            var typed = _root.queueDesktopEditorJob(terminal, ["key", 0, false, false, clean], false);
        } else {
            if (!(code - 16)) {
                desktopEditorShift = !!phase;
            }
            if (phase * (code - 16) * (code - 17)) {
                if (!(code - 13) + control * !(code - 68)) {
                    var submitted = _root.queueDesktopEditorJob(terminal, ["send", code, control], false);
                } else {
                    if (!(code - 33) + !(code - 34)) {
                        var moved = _root.scrollDesktopShell(terminal, terminal.top + terminal.pageRows * (1 - 2 * !(code - 33)));
                    } else {
                        var keys = ",8,35,36,37,38,39,40,46,";
                        if ((keys.indexOf("," + code + ",") + 1) + control * !(code - 65)) {
                            var queued = _root.queueDesktopEditorJob(terminal, ["key", code, control, desktopEditorShift, ""], false);
                        } else {
                            handled = !(control * !(code - 87) + !(code - 27) + !(code - 112) + !(code - 118) + !(code - 119));
                        }
                    }
                }
            }
        }
    }
    return handled;
};
