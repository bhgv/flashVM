// Copyright (c) 2026 bhgv
// EN: Apply a copied placement and cache decoded image pixels on the display owner.
// RU: Применять размещение и хранить декодированные пиксели у владельца отображения.


// EN: Set the borrowed MovieClip's matrix from six copied geometry scalars.
// RU: Установить матрицу MovieClip по шести скопированным числам.
placeDesktopSVGObject = function(clip, value) {
    if (value) {
        var transform = clip.transform;
        var matrix = transform.matrix;
        matrix.a = value[0];
        matrix.b = value[1];
        matrix.c = value[2];
        matrix.d = value[3];
        matrix.tx = value[4];
        matrix.ty = value[5];
        transform.matrix = matrix;
    }
};


// EN: Place the decoded bitmap on this layer's ready leaf and advance delivery.
// RU: Разместить декодированный растр в компоненте слоя и продолжить доставку.
attachDesktopSVGImage = function(editor, layer, state, matrix, bitmap) {
    if (bitmap) {
        var placed = _root.placeDesktopSVGObject(state.target, matrix);
        var attached = state.target.attachBitmap(bitmap, 1, "never", true);
    } else {
        editor.sceneNotice = "Cannot decode a scene image.";
    }
    var shown = _root.finishDesktopSVGPart(editor, layer, state);
};


// EN: Receive a layer's bounded asset fragment at offset and cache its pixels
// across the editable and adjacent frames. The decoder owns its copied source.
// RU: Принять часть ресурса слоя по смещению и сохранить пиксели в общем кэше
// текущего и соседних кадров. Копией исходника владеет декодер.
receiveDesktopSVGImage = function(editor, layer, state, result, offset) {
    var token = result[6][0];
    var bitmap = editor.sceneImages[token];
    if (bitmap) {
        var shown = _root.attachDesktopSVGImage(editor, layer, state, result[7], bitmap);
    } else {
        if (!offset) {
            state.source = [];
        }
        var stored = state.source.push(result[3]);
        if (!result[5]) {
            var more = _root.continueDesktopSVGPath(editor, layer, state, result[4]);
        } else {
            var matrix = result[7];
            var source = state.source.join("");
            state.source = false;
            state.imageTask = _root.decodeDesktopSVGImage(source, function(bitmap) {
                var current = layer.painted[state.id];
                if (!editor.closed * !!current * !(state.generation - editor.geometry) *
                    !(state.delivery - current.delivery)) {
                    current.imageTask = false;
                    if (!!bitmap * !editor.sceneImages[token]) {
                        editor.sceneImages[token] = bitmap;
                        var entry = editor.sceneImageOrder.push(token);
                        if (Math.max(0, entry - 8)) {
                            var stale = editor.sceneImageOrder.shift();
                            editor.sceneImages[stale] = false;
                        }
                    }
                    var attached = _root.attachDesktopSVGImage(editor, layer, current, matrix, bitmap);
                }
            });
        }
    }
};
