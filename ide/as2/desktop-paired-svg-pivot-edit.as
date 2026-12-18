// Copyright (c) 2026 bhgv
// EN: Apply a snapped rotation center as one undoable SVG document edit.
// RU: Применять привязанный центр вращения одной отменяемой правкой SVG.


// EN: Preview or commit the snapped center in point for the figure captured in edit.
// Clear the draft and preserve Undo when the center returns to its starting point.
// RU: Показать или сохранить привязанный центр point для фигуры, захваченной в edit.
// При возврате центра в исходную точку убрать черновик и сохранить историю Undo.
moveDesktopSVGPivot = function(model, edit, point, release) {
    var before = edit[3];
    model.pivotDraft = false;
    if (Math.abs(point[0] - before[0]) + Math.abs(point[1] - before[1])) {
        if (release) {
            var changed = edit[0].slice();
            changed[11] = point;
            changed[5] = 0;
            var list = model.shapes.slice();
            list[edit[7][0]] = changed;
            var committed = model.commit(list);
        } else {
            model.pivotDraft = point;
        }
    }
};
