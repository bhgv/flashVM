// Copyright (c) 2026 bhgv
// EN: Edit X, Y, W and H in the property bar and commit through the document worker.
// RU: Править X, Y, W и H в панели свойств и применять через поток документа.


// EN: Start editing command id, or place the caret at stage x/y in the current draft.
// RU: Начать правку команды id или поместить курсор текущего черновика в точку сцены x/y.
pressDesktopSVGMeasure = function(editor, id, x, y) {
    var bar = editor.pane.getInstanceAtDepth(14);
    var cell = bar.getInstanceAtDepth(id);
    if (cell.measureEnabled) {
        var entry = editor.objectIdEdit;
        if (!!entry.inline * !(entry.inline - id)) {
            if (!entry.pending) {
                var at = cell.getTextScalarAtPoint(2, x, y);
                if (at + 1) {
                    entry.caret = at + cell.measureOffset;
                    entry.anchor = entry.caret;
                    var painted = _root.paintDesktopSVGId(editor);
                }
            }
        } else {
            var index = id - 90;
            var field = _root.desktopSVGNumericFields(editor)[index];
            var opened = _root.openDesktopSVGField(editor, editor.frame[5][2], field[0],
                "" + field[1], "objectGeometry" + index, 7, id);
        }
    }
};


// EN: Release the draft on an outside press, without consuming that pointer event.
// RU: Снять ввод при нажатии вне поля, пропуская то же событие указателя дальше.
blurDesktopSVGMeasure = function(editor, code, x, y) {
    var hit = _root.desktopSVGPropertyBarHit(editor, x, y);
    var pointed = desktopPointerPane._desktopVector;
    if (!!editor.closed + !!(code - 1) + !hit + !!(hit - editor.objectIdEdit.inline) +
        !pointed + !!(pointed.slot - editor.slot)) {
        var closed = _root.closeDesktopSVGId(editor);
    }
};


// EN: Replace the selected range within the draft's character limit and clear its previous error.
// RU: Заменить выделенный диапазон в пределах длины черновика и убрать прежнюю ошибку.
replaceDesktopSVGMeasureText = function(entry, start, end, text) {
    var inserted = text.substr(0, entry.limit - entry.value.length + end - start);
    entry.value = entry.value.substr(0, start) + inserted + entry.value.substr(end);
    entry.caret = start + inserted.length;
    entry.anchor = entry.caret;
    entry.error = "";
};


// EN: Apply a native keyboard event or committed text to this editor's active geometry entry.
// RU: Передать клавишу или готовый текст активному полю геометрии редактора.
handleDesktopSVGMeasureKey = function(editor, entry, kind, code, phase, text, control) {
    if (!entry.pending) {
        if (!(kind - 4) * !!text) {
            var start = Math.min(entry.anchor, entry.caret);
            var end = Math.max(entry.anchor, entry.caret);
            var inserted = _root.replaceDesktopSVGMeasureText(entry, start, end, text);
            var painted = _root.paintDesktopSVGId(editor);
        }
        if (!(kind - 1) * phase) {
            if (!(code - 27)) {
                var cancelled = _root.closeDesktopSVGId(editor);
            } else {
                if (!(code - 13) + !(code - 9)) {
                    entry.nextField = 0;
                    if (!(code - 9)) {
                        var order = [90, 91, 94, 95];
                        var at = entry.inline - 90 - 2 * !!Math.max(0, entry.inline - 91);
                        entry.nextField = order[(at + 5 - 2 * desktopEditorShift) % 4];
                    }
                    var saved = _root.submitDesktopSVGId(editor, entry);
                } else {
                    var edited = _root.editDesktopSVGMeasureKey(editor, entry, code, control);
                }
            }
        }
    }
    return true;
};


// EN: Change the active draft from an editing key, carrying Control and the current Shift state.
// RU: Изменить активный черновик клавишей правки с учётом Control и текущего Shift.
editDesktopSVGMeasureKey = function(editor, entry, code, control) {
    var start = Math.min(entry.anchor, entry.caret);
    var end = Math.max(entry.anchor, entry.caret);
    if (!(code - 8) + !(code - 46)) {
        if (!(end - start)) {
            start = Math.max(0, start - !(code - 8));
            end = Math.min(entry.value.length, end + !(code - 46));
        }
        var deleted = _root.replaceDesktopSVGMeasureText(entry, start, end, "");
        var painted = _root.paintDesktopSVGId(editor);
    }
    if (control * !(code - 65)) {
        entry.anchor = 0;
        entry.caret = entry.value.length;
        var painted = _root.paintDesktopSVGId(editor);
    }
    if (!(code - 35) + !(code - 36) + !(code - 37) + !(code - 39)) {
        var moved = _root.moveDesktopSVGMeasureCaret(entry, code, start, end, !!desktopEditorShift);
        var painted = _root.paintDesktopSVGId(editor);
    }
};


// EN: Move the draft's caret with an arrow or Home/End, extending selection while Shift is held.
// RU: Переместить курсор стрелкой или Home/End, расширяя выделение при зажатом Shift.
moveDesktopSVGMeasureCaret = function(entry, code, start, end, shift) {
    if (!(code - 35)) {
        entry.caret = entry.value.length;
    } else {
        if (!(code - 36)) {
            entry.caret = 0;
        } else {
            var right = !(code - 39);
            if (!shift * !!(end - start)) {
                entry.caret = start + right * (end - start);
            } else {
                entry.caret = Math.max(0, Math.min(entry.value.length, entry.caret + 2 * right - 1));
            }
        }
    }
    if (!shift) {
        entry.anchor = entry.caret;
    }
};
