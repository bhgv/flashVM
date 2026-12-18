// Copyright (c) 2026 bhgv
// EN: Present a drag using the existing path and image clips.
// RU: Показывать перетаскивание существующими клипами контуров и изображений.


// EN: Apply a page-space delta over the clip's original local matrix, or restore it.
// RU: Наложить изменение в координатах листа на исходную матрицу клипа или восстановить её.
placeDesktopSVGDrag = function(clip, value) {
    if (clip) {
        var saved = clip.svgDragBase;
        if (value) {
            if (!saved) {
                var matrix = clip.transform.matrix;
                saved = [matrix.a, matrix.b, matrix.c, matrix.d, matrix.tx, matrix.ty];
                clip.svgDragBase = saved;
            }
            var a = value[0];
            var b = value[1];
            var c = value[2];
            var d = value[3];
            var mapped = [a * saved[0] + c * saved[1], b * saved[0] + d * saved[1],
                a * saved[2] + c * saved[3], b * saved[2] + d * saved[3],
                a * saved[4] + c * saved[5] + value[4], b * saved[4] + d * saved[5] + value[5]];
            var shown = _root.placeDesktopSVGObject(clip, mapped);
        } else {
            if (saved) {
                var restored = _root.placeDesktopSVGObject(clip, saved);
                clip.svgDragBase = false;
            }
        }
    }
};


// EN: Apply the worker's matrix and IDs or withdraw the previous transient preview.
// RU: Применить матрицу и ID потока или снять предыдущий временный предпросмотр.
paintDesktopSVGObjectDrag = function(editor, preview) {
    var ids = preview[0];
    if (!preview) {
        ids = editor.transformIds;
    }
    if (ids.length) {
        var at = 0;
        while (Math.max(0, ids.length - at)) {
            var placed = _root.placeDesktopSVGDrag(editor.painted[ids[at]].clip, preview[1]);
            at = at + 1;
        }
        var guide = editor.paths.getInstanceAtDepth(40);
        var marks = _root.placeDesktopSVGDrag(guide, preview[1]);
        editor.transformIds = preview[0];
        if (preview) {
            var shown = _root.presentDesktopEditor(editor.pane);
        }
    }
};
