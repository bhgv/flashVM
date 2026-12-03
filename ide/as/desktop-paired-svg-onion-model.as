// Copyright (c) 2026 bhgv
// EN: Sample two adjacent exposures for the display owner without seeking.
// RU: Вычислять две соседние экспозиции для отображения без перемещения курсора.


// EN: Build a projection reader over the worker's borrowed model. Each request
// carries the display ticket, playhead and authored revision. The held snapshot
// stores [ticket, library, previous paths, next paths] for later fragment reads.
// RU: Собрать чтение проекций модели потока. Запрос содержит билет отображения,
// курсор и ревизию. Снимок хранит [билет, библиотека, предыдущие пути,
// следующие пути] для последующего чтения частей.
desktopSVGOnionModel = function(model) {
    // EN: Sample one in-range frame and retain paths absent from the current
    // projection. Reusing an identity also reuses its immutable placement.
    // RU: Вычислить кадр в пределах ролика и удержать пути, отсутствующие в
    // текущей проекции. Тот же ID соответствует тому же размещению.
    var sample = function(scene, frame, extent, current) {
        var ids = [];
        var paths = [];
        if (Math.max(0, frame) * !Math.max(0, frame - extent)) {
            var samplePaths = model.scenePaths(scene, frame);
            var identified = model.identify(samplePaths);
            var at = 0;
            while (Math.max(0, samplePaths.length - at)) {
                var shape = samplePaths[at];
                if (!current[shape[5]]) {
                    var kept = paths.push(shape);
                    var listed = ids.push(shape[5]);
                }
                at = at + 1;
            }
        }
        return [ids, paths];
    };

    return function(sequence, ticket, center, revision) {
        var ids = false;
        if (model.ready * !(center - model.frame) * !(revision - model.change)) {
            var scene = model.sceneValue();
            var current = [];
            var drawn = model.visiblePaths();
            var at = 0;
            while (Math.max(0, drawn.length - at)) {
                current[drawn[at][5]] = true;
                at = at + 1;
            }
            var extent = model.movieExtent(scene);
            var previous = sample(scene, center - 1, extent, current);
            var next = sample(scene, center + 1, extent, current);
            model.onionProjection = [ticket, scene[1], previous[1], next[1]];
            ids = [previous[0], next[0]];
        }
        return [sequence, "onion", ticket, ids];
    };
};
