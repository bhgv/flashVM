// Copyright (c) 2026 bhgv
// EN: Display X, Y, W and H fields and validation inside the SVG pane.
// RU: Показывать поля X, Y, W и H и результат проверки внутри панели SVG.


// EN: Allocate four fields on bar showing the worker's values, or dashes without a selection.
// RU: Создать в bar четыре поля со значениями из потока, без выделения показывать прочерки.
paintDesktopSVGMeasureBar = function(bar, measures, fields, picked) {
    var indices = [0, 1, 4, 5];
    var at = 0;
    while (Math.max(0, indices.length - at)) {
        var index = indices[at];
        var command = index + 90;
        var x = Math.floor(at * measures / 4);
        var width = Math.floor((at + 1) * measures / 4) - x - 1;
        var cell = bar.createEmptyMovieClip("property" + command, command);
        cell._x = x;
        cell._hitWidth = width;
        cell._hitHeight = 18;
        cell.measureWidth = Math.max(1, width - 12);
        cell.measureEnabled = picked;
        cell.measureValue = "—";
        if (picked) {
            cell.measureValue = "" + fields[index][1];
        }
        var label = cell.createTextField("name", 1, 0, 0, 12, 18);
        var value = cell.createTextField("value", 2, 12, 0, cell.measureWidth, 18);
        var format = label.getNewTextFormat();
        format.size = 10;
        format.color = 2437954;
        var styledLabel = label.setNewTextFormat(format);
        if (!picked) {
            format.color = 6909803;
        }
        var styledValue = value.setNewTextFormat(format);
        label.text = fields[index][0];
        var drawn = _root.paintDesktopSVGMeasureValue(cell, false);
        at = at + 1;
    }
};


// EN: Update a single cell from its optional draft entry, retaining the text field on input.
// RU: Обновить ячейку по её черновику, сохраняя текстовое поле при вводе.
paintDesktopSVGMeasureValue = function(cell, entry) {
    var active = !!entry;
    var mode = active + !!entry.error;
    var width = cell.measureWidth;
    var background = 14606830 + 2170385 * cell.measureEnabled;
    if (!cell.measurePainted + !!(mode - cell.measureMode)) {
        var edges = [10792885, 3304618, 11877156];
        var cleared = cell.clear();
        var edge = _root.paintDesktopSVGRect(cell, 12, 0, width, 18, edges[mode]);
        var well = _root.paintDesktopSVGRect(cell, 13, 1, width - 2, 16, background);
        cell.measureMode = mode;
        cell.measurePainted = true;
    }
    var value = cell.measureValue;
    var offset = 0;
    var anchor = 0 - 1;
    var caret = 0 - 1;
    var capacity = Math.max(1, Math.floor((width - 4) / 6));
    if (active) {
        value = entry.value;
        offset = Math.max(0, entry.caret - capacity);
        anchor = Math.max(0, Math.min(capacity, entry.anchor - offset));
        caret = entry.caret - offset;
    }
    var field = cell.getInstanceAtDepth(2);
    field.text = value.substr(offset, capacity);
    cell.measureOffset = offset;
    var selection = field.setSelectionPreview(anchor, caret, 13426431, 2315690);
};


// EN: Show or clear the fault returned by the worker beside the edited cell.
// RU: Показать или убрать сообщение потока рядом с редактируемым полем.
paintDesktopSVGMeasureError = function(editor, bar, cell, error) {
    var pane = editor.pane;
    var old = pane.getInstanceAtDepth(22);
    if (error) {
        var width = Math.min(pane._hitWidth - 8, 15 + error.length * 6);
        var height = 20 + 15 * !!Math.max(0, 15 + error.length * 6 - width);
        var note = pane.createEmptyMovieClip("geometryError", 22);
        note._x = Math.min(cell._x + bar._x, pane._hitWidth - width - 4);
        note._y = editor.paper._y;
        var back = _root.paintDesktopSVGRect(note, 0, 0, width, height, 16771813);
        var field = note.createTextField("error", 1, 4, 0, width - 8, height);
        var format = field.getNewTextFormat();
        format.size = 10;
        format.color = 9120030;
        var styled = field.setNewTextFormat(format);
        field.multiline = true;
        field.wordWrap = true;
        field.text = error;
    } else {
        if (old) {
            var removed = old.removeMovieClip();
        }
    }
};


// EN: Draw the entry, or restore the acknowledged value if entry is absent, in a single cell.
// RU: Показать ввод или восстановить подтверждённое значение в одной ячейке, если ввода нет.
paintDesktopSVGMeasure = function(editor, command, entry) {
    var bar = editor.pane.getInstanceAtDepth(14);
    var cell = bar.getInstanceAtDepth(command);
    if (cell) {
        var painted = _root.paintDesktopSVGMeasureValue(cell, entry);
    }
    var error = _root.paintDesktopSVGMeasureError(editor, bar, cell, entry.error);
};
