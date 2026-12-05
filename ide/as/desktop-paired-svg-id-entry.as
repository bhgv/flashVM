// Copyright (c) 2026 bhgv
// EN: Edit the selected object's ID in a pane-local field on the MovieClip owner.
// RU: Редактировать ID выбранного объекта в поле панели у владельца MovieClip.


// EN: Redraw the borrowed pane's ID field from owner-local input state.
// RU: Перерисовать поле ID панели по локальному состоянию ввода владельца.
paintDesktopSVGId = function(editor) {
    var entry = editor.objectIdEdit;
    var pane = editor.pane;
    if (!!entry * !!pane) {
        var field = pane.getInstanceAtDepth(13);
        if (!field) {
            var width = Math.min(380, pane._hitWidth - 2 * editor.gutter - 4);
            field = pane.createEmptyMovieClip("objectIdField", 13);
            field._x = (pane._hitWidth - width) / 2;
            field._y = 28;
            var background = _root.paintDesktopSVGRect(field, 0, 0, width, 54, 14739684);
            var input = _root.paintDesktopSVGRect(field, 4, 17, width - 8, 18, 16777215);
            var title = field.createTextField("title", 1, 5, 1, width - 10, 16);
            title.text = entry.title;
            var value = field.createTextField("value", 2, 6, 18, width - 12, 16);
            var hint = field.createTextField("hint", 3, 5, 36, width - 10, 17);
        }
        var visible = Math.max(8, Math.floor((field.value._width - 10) / 7));
        var tail = entry.value.substr(Math.max(0, entry.value.length - visible));
        field.value.text = tail + "|";
        var message = entry.error;
        if (!message) {
            message = "Enter to apply   Esc to cancel";
        }
        field.hint.text = message;
    }
};


// EN: Begin editing the currently displayed selection, retaining its render identity.
// RU: Начать ввод для показанного выделения, сохранив его ID отображения.
openDesktopSVGId = function(editor) {
    var selection = editor.frame[5];
    if (selection.length * !editor.objectIdEdit) {
        var opened = _root.openDesktopSVGField(editor, selection[2], "Object ID", selection[3], "", 65);
    }
};


// EN: Open the pane text field for an object ID or named scene operation.
// RU: Открыть поле панели для ID объекта или именованной команды сцены.
openDesktopSVGField = function(editor, identity, title, value, action, limit) {
    editor.objectIdSerial = editor.objectIdSerial + 1;
    var entry = [identity, editor.objectIdSerial];
    entry.title = title;
    entry.value = value;
    entry.all = !!value;
    entry.action = action;
    entry.limit = limit;
    editor.objectIdEdit = entry;
    var painted = _root.paintDesktopSVGId(editor);
    var shown = _root.presentDesktopEditor(editor.pane);
};


// EN: Dismiss the transient field, leaving the worker-owned name untouched.
// RU: Скрыть временное поле, сохранив имя, которым владеет поток документа.
closeDesktopSVGId = function(editor) {
    if (editor.objectIdEdit) {
        editor.objectIdEdit = false;
        var field = editor.pane.getInstanceAtDepth(13);
        if (field) {
            var removed = field.removeMovieClip();
            var shown = _root.presentDesktopEditor(editor.pane);
        }
    }
};


// EN: Keep checked names, labels and movie timing open until validation succeeds.
// RU: Сохранять поля имён, меток и темпа ролика до успешной проверки.
submitDesktopSVGId = function(editor, entry) {
    if (!entry.action.indexOf("clipProperty")) {
        var library = _root.submitDesktopClipField(editor, entry);
    } else {
        var object = _root.submitDesktopObjectField(editor, entry);
    }
};


// EN: Submit ordinary object and scene fields through their existing routes.
// RU: Отправить обычные поля объектов и сцены через существующие маршруты.
submitDesktopObjectField = function(editor, entry) {
    var checked = !entry.action.indexOf("frameLabel") + !entry.action.indexOf("movieTiming") +
        !entry.action.indexOf("objectStyle");
    if (!entry.action.indexOf("objectGeometry")) {
        var numeric = _root.sendDesktopSVGId(editor, entry, "objectGeometry");
    } else {
        if (!!entry.action * !checked) {
            var closed = _root.closeDesktopSVGId(editor);
            var submitted = _root.submitDesktopSceneEntry(editor, entry.action, entry.value, entry[0]);
        } else {
            var operation = "name";
            if (entry.action) {
                operation = entry.action;
            }
            var queued = _root.sendDesktopSVGId(editor, entry, operation);
        }
    }
};


// EN: Send a checked field to the document worker for validation.
// The field remains owned by the pane and ignores replies to superseded entries.
// RU: Передать проверяемое поле потоку документа. Поле принадлежит
// панели и игнорирует ответы для уже заменённых полей.
sendDesktopSVGId = function(editor, entry, operation) {
    entry.pending = true;
    var value = entry.value;
    if (!operation.indexOf("objectGeometry")) {
        value = [entry.action.substr(14) * 1, value];
    }
    var queued = _root.queueDesktopEditorJob(editor, [operation, entry[0], value], function(result) {
        if (!editor.closed) {
            var current = editor.objectIdEdit;
            if (!result[1].indexOf("nameRefused")) {
                if (!(current[1] - entry[1])) {
                    current.pending = false;
                    current.error = result[2];
                    var painted = _root.paintDesktopSVGId(editor);
                    var shown = _root.presentDesktopEditor(editor.pane);
                }
            } else {
                if (!(current[1] - entry[1])) {
                    var closed = _root.closeDesktopSVGId(editor);
                }
                var applied = _root.applyDesktopSVG(editor, result);
            }
        }
    });
};


// EN: Handle copied native text or one key for the active ID field.
// RU: Обработать скопированный нативный текст или клавишу поля ID.
handleDesktopSVGIdKey = function(editor, kind, code, phase, text, control) {
    var entry = editor.objectIdEdit;
    var changed = false;
    var handled = true;
    if (entry.pending) {
        handled = !control + !!(code - 83);
    } else {
        if (!(kind - 4) * !!text) {
            var value = entry.value;
            if (entry.all) {
                value = "";
            }
            entry.value = (value + text).substr(0, entry.limit);
            entry.all = false;
            changed = true;
        }
        if (!(kind - 1) * phase) {
            if (!(code - 27)) {
                var cancelled = _root.closeDesktopSVGId(editor);
            }
            if (!(code - 13)) {
                var submitted = _root.submitDesktopSVGId(editor, entry);
            }
            if (control * !(code - 65)) {
                entry.all = true;
            }
            if (!(code - 8) + !(code - 46) * entry.all) {
                entry.value = entry.value.substr(0, Math.max(0, entry.value.length - 1) * !entry.all);
                entry.all = false;
                changed = true;
            }
        }
    }
    if (changed) {
        entry.error = "";
        var painted = _root.paintDesktopSVGId(editor);
        var shown = _root.presentDesktopEditor(editor.pane);
    }
    return !!handled;
};
