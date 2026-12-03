// Copyright (c) 2026 bhgv
// EN: Composite tinted adjacent exposures between the editable paths and guides.
// RU: Накладывать тонированные соседние экспозиции между рисунком и маркерами.

desktopSVGOnionColors = [13781850, 3243726]; // EN/RU: Previous and next RGB / RGB предыдущего и следующего.


// EN: Test whether this editor currently shows drawing aids. Playback and
// Movie Test suspend the pane-local preference for their duration.
// RU: Проверить видимость вспомогательных кадров. Проигрывание и проверка
// ролика приостанавливают настройку этой панели на время показа.
desktopSVGOnionActive = function(editor) {
    return !!editor.onionEnabled * !editor.closed * !!editor.frame * !!editor.paths *
        !editor.scenePlaying * !editor.sceneTesting;
};


// EN: Create one read-only layer for side 1 (previous) or 2 (next).
// Artwork uses depths 1–32 in paths. Selection guides begin at depth 40.
// RU: Создать слой подсказки для стороны 1 (назад) или 2 (вперёд).
// Рисунок занимает глубины 1–32 в paths, маркеры начинаются с глубины 40.
makeDesktopSVGOnionLayer = function(editor, side) {
    var layer = [];
    layer.onion = side;   // EN/RU: Side in the worker projection / сторона снимка.
    layer.pathIds = [];  // EN/RU: Copied paint order / порядок отрисовки.
    layer.painted = [];  // EN/RU: Owner-side deliveries / доставки владельца.
    var clip = editor.paths.createEmptyMovieClip("onion" + side, 35 + side);
    var transform = clip.transform;
    var tint = transform.colorTransform;
    tint.rgb = desktopSVGOnionColors[side - 1];
    tint.alphaMultiplier = 30 / 100;
    transform.colorTransform = tint;
    clip._visible = false;
    layer.paths = clip;  // EN/RU: Tinted group in page units / группа в координатах листа.
    return layer;
};


// EN: Find the first unfinished path of a borrowed preview layer.
// RU: Найти первый незавершённый путь в слое соседнего кадра.
firstDesktopSVGOnionPath = function(layer) {
    var ids = layer.pathIds;
    var at = 0;
    while (Math.max(0, ids.length - at) * layer.painted[ids[at]].ready) {
        at = at + 1;
    }
    return layer.painted[ids[at]];
};


// EN: Show only complete layers for the current editing frame. Return whether
// the camera's clipped bitmap needs updating because a layer changed visibility.
// RU: Показать готовые слои текущего кадра. Вернуть, надо ли обновить растровый
// вид при изменении видимости слоя.
showDesktopSVGOnion = function(editor) {
    var changed = false;
    var layers = editor.onionLayers;
    if (layers) {
        var current = _root.desktopSVGOnionActive(editor) * _root.matchesDesktopSVGOnion(editor) *
            !!editor.onionRequest[3];
        var at = 0;
        while (Math.max(0, layers.length - at)) {
            var layer = layers[at];
            var visible = !!(current * layer.pathIds.length * !_root.firstDesktopSVGOnionPath(layer));
            if (visible - layer.paths._visible) {
                layer.paths._visible = visible;
                changed = true;
            }
            at = at + 1;
        }
    }
    return changed;
};


// EN: Retire transient deliveries during pane replacement or close. Geometry
// generation checks retire late callbacks. The user's pane preference survives.
// RU: Освободить временные доставки при замене или закрытии панели. Поколение
// геометрии отсекает поздние ответы. Настройка пользователя сохраняется.
resetDesktopSVGOnion = function(editor) {
    var layers = editor.onionLayers;
    var at = 0;
    while (Math.max(0, layers.length - at)) {
        var state = _root.firstDesktopSVGOnionPath(layers[at]);
        if (state.imageTask) {
            var stopped = state.imageTask.cancel();
        }
        at = at + 1;
    }
    editor.onionLayers = false;
    editor.onionRequest = false;
};
