// Copyright (c) 2026 bhgv
// EN: Present copied draft and selection overlays above the vector paths.
// RU: Показать скопированный черновик и выделение поверх контуров.


// EN: Replace the active pane's copied transient paths and handles.
// RU: Заменить временные контуры и маркеры активной панели.
paintDesktopSVGDraft = function(editor) {
    var draft = editor.frame[7];
    var guides = editor.frame[5];
    var paths = editor.paths;
    var old = paths.getInstanceAtDepth(40);
    if (old) {
        var cleared = old.removeMovieClip();
    }
    var under = 0;
    if (guides.length) {
        under = guides[2];
    }
    var shown = editor.painted[under];
    if (shown) {
        shown.clip._visible = !draft.length;
    }
    if (draft.length + guides.length) {
        var clip = paths.createEmptyMovieClip("guides", 40);
        if (draft.length) {
            var state = [];
            state.clip = clip;
            var style = _root.beginDesktopSVGPath(clip, [draft[1], draft[2], draft[3]]);
            var painted = _root.replayDesktopSVGPath(state, draft[0]);
            var finished = clip.endFill();
        } else {
            var marks = _root.paintDesktopSVGGuides(clip, guides, editor.scale * editor.frame[4][0] / 100,
                editor.frame[3][0]);
        }
    }
};
