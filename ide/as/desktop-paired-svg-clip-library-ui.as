// Copyright (c) 2026 bhgv
// EN: Route linkage, script and placement actions for a selected library entry.
// RU: Направлять команды ID, кода и размещения выбранной записи библиотеки.


// EN: Find the editor's selected asset in list, falling back to the old row after removal.
// RU: Найти выбранный ресурс редактора в list, при удалении вернуться к прежней строке.
desktopSVGLibraryIndex = function(editor, list) {
    var index = 0;
    while (index < list.length && list[index][0] != editor.librarySlot) {
        index = index + 1;
    }
    if (index >= list.length) {
        index = Math.max(0, Math.min(list.length - 1, editor.libraryCursor));
    }
    return index;
};


// EN: Return the current library selection from the editor's displayed projection.
// RU: Вернуть выбранную запись библиотеки из показанного снимка редактора.
selectedDesktopLibraryEntry = function(editor) {
    var list = editor.frame[9][3];
    return list[_root.desktopSVGLibraryIndex(editor, list)];
};


// EN: Select a newly admitted slot in the library while retaining the canvas focus.
// RU: Показать новую запись библиотеки, сохранив фокус на листе.
selectDesktopLibraryClip = function(editor, slot) {
    var list = editor.frame[9][3];
    var at = 0;
    while (at < list.length && list[at][0] != slot) {
        at = at + 1;
    }
    if (at < list.length) {
        if (editor.librarySlot != slot) {
            editor.libraryTap = false;
        }
        editor.libraryCursor = at;
        editor.librarySlot = slot;
        editor.sceneTab = 3;
    }
};


// EN: Match two completed taps on the same entry in screen pixels and SDL time.
// RU: Сопоставить два завершённых касания записи по пикселям и времени SDL.
tapDesktopLibraryClip = function(editor, x, y, now) {
    var entry = _root.selectedDesktopLibraryEntry(editor);
    if (entry) {
        var old = editor.libraryTap;
        var elapsed = now - old[1];
        if (Math.max(0, 0 - elapsed)) {
            elapsed = elapsed + 65536 * 65536;
        }
        var close = Math.abs(x - old[2]) + Math.abs(y - old[3]);
        if (!!old * !(entry[0] - old[0]) * !Math.max(0, elapsed - 360) * !Math.max(0, close - 10)) {
            editor.libraryTap = false;
            var placed = _root.queueDesktopScene(editor, "place", entry[0]);
        } else {
            editor.libraryTap = [entry[0], now, x, y];
        }
    }
};


// EN: Dispatch the Edit, Code, Rename and ID buttons for the current entry.
// RU: Выполнить команды Edit, Code, Rename и ID для текущей записи.
pressDesktopLibraryClip = function(editor, code) {
    var entry = _root.selectedDesktopLibraryEntry(editor);
    if (entry) {
        if (!(code - 59)) {
            var edited = _root.queueDesktopScene(editor, "symbolEdit", entry[0]);
        }
        if (!(code - 83) * !!entry[3]) {
            var opened = _root.openDesktopClipSource(editor, entry[0]);
        }
        if (!(code - 84) + !(code - 85) * !!entry[3]) {
            var field = !(code - 85) * 1;
            var value = entry[1 + 3 * field];
            var title = "Library name";
            if (field) {
                title = "MovieClip linkage ID";
            }
            var serial = 0;
            if (entry[3]) {
                serial = entry[3];
            }
            var identity = [entry[0], field, [serial, value]];
            var opened = _root.openDesktopSVGField(editor, identity, title, value, "clipProperty", 65);
        }
    }
};


// EN: Apply a guarded name or linkage edit, keeping the field open on rejection.
// RU: Применить имя или ID с проверкой исходного значения. При отказе оставить поле.
submitDesktopClipField = function(editor, entry) {
    var identity = entry[0];
    entry.pending = true;
    var queued = _root.queueDesktopEditorJob(editor,
        ["clipProperty", identity[0], identity[1], entry.value, identity[2]], function(reply) {
            if (!editor.closed) {
                var current = editor.objectIdEdit;
                if (!(current[1] - entry[1])) {
                    if (reply[9][5]) {
                        current.pending = false;
                        current.error = reply[9][5];
                        var shown = _root.paintDesktopSVGId(editor);
                    } else {
                        var closed = _root.closeDesktopSVGId(editor);
                    }
                }
                var applied = _root.applyDesktopSVG(editor, reply);
            }
        });
};
