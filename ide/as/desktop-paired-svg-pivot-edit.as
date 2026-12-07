// Copyright (c) 2026 bhgv
// EN: Apply a snapped rotation center as one undoable SVG document edit.
// RU: Применять привязанный центр вращения одной отменяемой правкой SVG.


// EN: Preview a copied point or commit it to the gesture's original selected figure on release.
// RU: Показать скопированную точку или записать её в исходную фигуру жеста при отпускании.
moveDesktopSVGPivot = function(model, edit, point, release, moved) {
    if (moved) {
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
