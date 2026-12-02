// Copyright (c) 2026 bhgv
// EN: Apply only the current pane's changed paths and decorations.
// RU: Применять только изменённые контуры и оформление текущей панели.

// EN/RU: Bind paths at the document's paint order / Установить порядок контуров документа.
updateDesktopSVGPaths = function(editor, ids) {
    editor.projectionDirty = true;
    var paths = editor.paths;
    var previous = editor.pathIds;
    var retained = [];
    var index = 0;
    while (Math.max(0, ids.length - index)) {
        retained[ids[index]] = true;
        index = index + 1;
    }
    var at = 0;
    while (Math.max(0, previous.length - at)) {
        var id = previous[at];
        if (retained[id]) {
            var state = editor.painted[id];
            if (state) {
                var slot = paths.getInstanceAtDepth(1 + at);
                if (slot) {
                    var moved = slot.swapDepths(100 + at);
                }
            }
        } else {
            var state = editor.painted[id];
            if (state.imageTask) {
                var canceledImage = state.imageTask.cancel();
            }
            var removed = state.clip.removeMovieClip();
            editor.painted[id] = false;
            editor.plans[id] = false;
        }
        at = at + 1;
    }
    at = 0;
    while (Math.max(0, ids.length - at)) {
        var id = ids[at];
        var state = editor.painted[id];
        if (!state) {
            state = [];
            state.clip = paths.createEmptyMovieClip("path" + id, at + 1);
            state.id = id;
            state.ready = false;
            state.part = 0;
            state.generation = editor.geometry;
            editor.sceneDelivery = editor.sceneDelivery + 1;
            state.delivery = editor.sceneDelivery;
            editor.painted[id] = state;
            var cached = editor.plans[id];
            if (cached) {
                var reused = _root.reuseDesktopSVGPath(state, cached);
            } else {
                var building = _root.collectDesktopSVGPath(editor, state, 0);
            }
        } else {
            var moved = state.clip.swapDepths(at + 1);
        }
        at = at + 1;
    }
    editor.pathIds = ids;
};
