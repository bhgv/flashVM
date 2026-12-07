// Copyright (c) 2026 bhgv
// EN: Edit the selected object's ID in a pane-local field on the MovieClip owner.
// RU: Редактировать ID выбранного объекта в поле панели у владельца MovieClip.


// EN: Present the editor's draft in its bar cell or desktop property window.
// RU: Показать черновик редактора в ячейке панели или в окне свойств рабочего стола.
paintDesktopSVGId = function(editor) {
    if (!!editor.objectIdEdit * !!editor.pane) {
        var entry = editor.objectIdEdit;
        if (entry.inline) {
            var cell = editor.pane.getInstanceAtDepth(14).getInstanceAtDepth(entry.inline);
            if (!!cell.measureEnabled * !(editor.frame[5][2] - entry[0])) {
                var drawn = _root.paintDesktopSVGMeasure(editor, entry.inline, entry);
                var shown = _root.presentDesktopEditor(editor.pane);
            } else {
                var closed = _root.closeDesktopSVGId(editor);
            }
        } else {
            var drawn = _root.paintDesktopSVGProperty(editor, entry);
            var shown = _root.presentDesktopEditor();
        }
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


// EN: Open a draft for identity and action with a title, initial value and character limit.
// An optional inlineField is the geometry command depth in the editor's property bar.
// RU: Открыть черновик по ID и команде с заголовком, начальным значением и пределом длины.
// Необязательный inlineField указывает глубину команды геометрии в панели свойств.
openDesktopSVGField = function(editor, identity, title, value, action, limit, inlineField) {
    var previous = desktopSVGPropertyOwner;
    if (previous) {
        var closed = _root.closeDesktopSVGId(previous);
    }
    editor.objectIdSerial = editor.objectIdSerial + 1;
    var entry = [identity, editor.objectIdSerial];
    entry.title = title;
    entry.value = value;
    entry.all = !!value;
    entry.action = action;
    entry.limit = limit;
    entry.inline = inlineField;
    if (inlineField) {
        entry.anchor = 0;
        entry.caret = value.length;
    }
    editor.objectIdEdit = entry;
    desktopSVGPropertyOwner = editor;
    var painted = _root.paintDesktopSVGId(editor);
};


// EN: Dismiss the editor's draft and restore the last accepted field on screen.
// RU: Закрыть черновик редактора и восстановить последнее принятое значение на экране.
closeDesktopSVGId = function(editor) {
    var entry = editor.objectIdEdit;
    if (entry) {
        editor.objectIdEdit = false;
        desktopSVGPropertyOwner = false;
        if (entry.inline) {
            if (editor.pane) {
                var drawn = _root.paintDesktopSVGMeasure(editor, entry.inline, false);
                var shown = _root.presentDesktopEditor(editor.pane);
            }
        } else {
            var field = desktopFront.getInstanceAtDepth(21);
            if (field) {
                var removed = field.removeMovieClip();
                var shown = _root.presentDesktopEditor();
            }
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
            var active = !!current * !(current[1] - entry[1]);
            if (!result[1].indexOf("nameRefused")) {
                if (active) {
                    current.pending = false;
                    current.error = result[2];
                    var painted = _root.paintDesktopSVGId(editor);
                }
            } else {
                if (active) {
                    var closed = _root.closeDesktopSVGId(editor);
                }
                var applied = _root.applyDesktopSVG(editor, result);
                // EN: The accepted edit gives the transformed paths new render identities.
                // RU: После принятой правки преобразованные контуры получают новые ID отображения.
                if (active * !!entry.nextField) {
                    var opened = _root.pressDesktopSVGMeasure(editor, entry.nextField);
                }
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
    }
    return !!handled;
};
