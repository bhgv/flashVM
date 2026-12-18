// Copyright (c) 2026 bhgv
// EN: Draw the candidate key drop above the timeline cells.
// RU: Рисовать предполагаемое место ключа поверх ячеек таймлайна.


// EN: Replace a palette-local outline only when its rectangle or validity
// changes. Box is [x, y, width, height, allowed] or false to clear it.
// RU: Обновить рамку палитры при смене её прямоугольника или допустимости.
// Box содержит [x, y, ширина, высота, разрешено] либо false для снятия рамки.
showDesktopSVGKeyDrop = function(editor, box) {
    var palette = editor.scenePalette;
    var old = palette.keyDrop;
    var changed = false;
    if (!!palette * !!box) {
        var matches = !!old * !(old._x - box[0]) * !(old._y - box[1]) *
            !(old.cellWidth - box[2]) * !(old.allowed - box[4]);
        if (!matches) {
            var clip = palette.createEmptyMovieClip("keyDrop", 4);
            clip._x = box[0];
            clip._y = box[1];
            clip.cellWidth = box[2]; // EN/RU: Cached cell width / ширина ячейки.
            clip.allowed = box[4];   // EN/RU: Cached drop validity / допустимость переноса.
            var ink = 12864066;
            if (box[4]) {
                ink = 1605986;
            }
            var top = _root.paintDesktopSVGRect(clip, 0, 0, box[2], 2, ink);
            var bottom = _root.paintDesktopSVGRect(clip, 0, box[3] - 2, box[2], 2, ink);
            var strokeWidth = Math.min(2, box[2]);
            var left = _root.paintDesktopSVGRect(clip, 0, 2, strokeWidth, box[3] - 4, ink);
            var right = _root.paintDesktopSVGRect(clip, box[2] - strokeWidth, 2, strokeWidth, box[3] - 4, ink);
            palette.keyDrop = clip;
            changed = true;
        }
    } else {
        if (old) {
            var removed = old.removeMovieClip();
            palette.keyDrop = false;
            changed = true;
        }
    }
    if (changed) {
        desktopScenePalettesDirty = true;
        var shown = _root.presentDesktopEditor();
    }
};
