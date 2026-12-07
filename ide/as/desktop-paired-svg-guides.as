// Copyright (c) 2026 bhgv
// EN: Present copied draft and selection overlays above the vector paths.
// RU: Показать скопированный черновик и выделение поверх контуров.


// EN: Replace the active pane's copied transient paths and handles.
// RU: Заменить временные контуры и маркеры активной панели.
paintDesktopSVGDraft = function(editor) {
    var draft = editor.frame[7][0];
    var guides = editor.frame[5];
    var paths = editor.paths;
    var zoom = editor.frame[4][0];
    var tool = editor.frame[3][0];
    var key = tool + "|" + zoom + "|" + guides[2] + "|" + guides[1] + "|" + guides[5] + "|" + guides[6] +
        "|" + draft.join("|");
    var changed = !!key.indexOf(editor.guideKey) + Math.abs(editor.guideKey.length - key.length);
    if (changed) {
        editor.guideKey = key;
        var old = paths.getInstanceAtDepth(40);
        if (old) {
            var cleared = old.removeMovieClip();
        }
        if (editor.hiddenPath) {
            editor.hiddenPath.clip._visible = true;
            editor.hiddenPath = false;
        }
        if (draft.length + guides.length) {
            var clip = paths.createEmptyMovieClip("guides", 40);
            if (draft.length) {
                var shown = editor.painted[guides[2]];
                if (!!shown * !draft[4]) {
                    shown.clip._visible = false;
                    editor.hiddenPath = shown;
                }
                var state = [];
                state.clip = clip;
                var style = _root.beginDesktopSVGPath(clip, [draft[1], draft[2], draft[3], draft[5], draft[6]]);
                var painted = _root.replayDesktopSVGPath(state, draft[0]);
                var finished = clip.endFill();
                if (guides[5]) {
                    var pivot = _root.paintDesktopSVGPivot(clip, guides[5], editor.scale * zoom / 100, guides[6]);
                }
            } else {
                var marks = _root.paintDesktopSVGGuides(clip, guides, editor.scale * zoom / 100, tool);
            }
        }
    }
    var markers = editor.frame[7][1];
    if (markers) {
        var count = markers.length / 2;
        if (!editor.nodePreview + !!changed + !!Math.abs(editor.nodePreview.count - count)) {
            if (editor.nodePreview) {
                var stale = editor.nodePreview.removeMovieClip();
            }
            editor.nodePreview = paths.createEmptyMovieClip("nodePreview", 41);
            editor.nodePreview.count = count;
            var weight = 1 / Math.max(editor.scale * zoom / 100, 1 / 8);
            var at = 0;
            while (Math.max(0, count - at)) {
                var marker = editor.nodePreview.createEmptyMovieClip("handle" + at, at + 1);
                var marked = _root.paintDesktopSVGRect(marker, 0 - 3 * weight, 0 - 3 * weight,
                    6 * weight, 6 * weight, 2581959);
                at = at + 1;
            }
            changed = 1;
        }
        var at = 0;
        while (Math.max(0, count - at)) {
            var marker = editor.nodePreview.getInstanceAtDepth(at + 1);
            var x = markers[at * 2];
            var y = markers[at * 2 + 1];
            if (Math.abs(marker._x - x) + Math.abs(marker._y - y)) {
                marker._x = x;
                marker._y = y;
                changed = 1;
            }
            at = at + 1;
        }
    } else {
        if (editor.nodePreview) {
            var retired = editor.nodePreview.removeMovieClip();
            editor.nodePreview = false;
            changed = 1;
        }
    }
    return !!changed;
};
