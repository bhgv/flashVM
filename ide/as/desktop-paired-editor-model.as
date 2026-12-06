// Copyright (c) 2026 bhgv
// EN: Source text and coordinate operations inside the editor's AS worker.
// RU: Исходный текст и координаты внутри отдельного потока редактора.


// EN: Initialize private UTF-16 coordinates from the scalar snapshot.
// RU: Инициализировать частные координаты UTF-16 по снимку в скалярах.
makeDesktopEditorModel = function(source, anchor, caret) {
    var model = [];
    model.text = source;
    model.change = 0;
    model.changedAt = source.length;
    model.undo = [];
    model.redo = [];
    model.historySize = 0;
    model.top = 0;
    model.line = 1;
    model.lineCount = Math.max(1, source.split("\n").length);
    model.rows = 10;
    model.projectionLine = 0;
    model.projectionStart = 0;
    model.column = 0 - 1;

    model.pendingAnchor = anchor;
    model.pendingCaret = caret;
    return model;
};
