// Copyright (c) 2026 bhgv
// EN: Apply only the current pane's changed paths and decorations.
// RU: Применять только изменённые контуры и оформление текущей панели.

// EN: Reconcile one display layer's clips in copied path order. The editable
// layer is the editor itself. Adjacent exposures defer fragment reads until idle.
// RU: Согласовать клипы слоя с порядком путей. Редактируемый слой принадлежит
// самому редактору. Соседние экспозиции читают части в паузах работы.
updateDesktopSVGPaths = function(editor, layer, ids) {
    editor.projectionDirty = true;
    var paths = layer.paths;
    var previous = layer.pathIds;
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
            var state = layer.painted[id];
            if (state) {
                var slot = paths.getInstanceAtDepth(1 + at);
                if (slot) {
                    var moved = slot.swapDepths(100 + at);
                }
            }
        } else {
            var state = layer.painted[id];
            if (state.imageTask) {
                var canceledImage = state.imageTask.cancel();
            }
            var removed = state.clip.removeMovieClip();
            layer.painted[id] = false;
            if (!layer.onion) {
                editor.plans[id] = false;
            }
        }
        at = at + 1;
    }
    at = 0;
    while (Math.max(0, ids.length - at)) {
        var id = ids[at];
        var state = layer.painted[id];
        if (!state) {
            state = [];
            state.clip = paths.createEmptyMovieClip("path" + id, at + 1);
            state.id = id;
            state.ready = false;
            state.part = 0;
            state.offset = 0;
            state.generation = editor.geometry;
            editor.sceneDelivery = editor.sceneDelivery + 1;
            state.delivery = editor.sceneDelivery;
            layer.painted[id] = state;
            if (!layer.onion) {
                var cached = editor.plans[id];
                if (cached) {
                    var reused = _root.reuseDesktopSVGPath(state, cached);
                } else {
                    var building = _root.collectDesktopSVGPath(editor, layer, state, 0);
                }
            }
        } else {
            var moved = state.clip.swapDepths(at + 1);
        }
        at = at + 1;
    }
    layer.pathIds = ids;
};
