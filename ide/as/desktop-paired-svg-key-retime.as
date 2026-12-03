// Copyright (c) 2026 bhgv
// EN: Move or duplicate one authored key on a worker-owned layer.
// RU: Переносить или дублировать один ключ слоя в потоке документа.


// EN: Build a reducer borrowing the document model. The ordered request
// contains layer index, source frame, destination frame, copy flag and the
// revision shown when the gesture started. Refusals leave history intact.
// RU: Собрать обработчик модели. Запрос содержит индекс слоя, исходный кадр,
// кадр назначения, признак копирования и ревизию, видимую при начале жеста.
// При отказе история правок сохраняется.
desktopSVGKeyRetime = function(model) {
    return function(scene, request) {
        var layer = request[0];
        var from = request[1];
        var to = request[2];
        var copy = request[3];
        var track = scene[0][layer];
        var validTo = Math.max(0, to) * !Math.max(0, to - 120) * !(to - Math.floor(to));
        if (!track + !!(model.change - request[4])) {
            model.sceneError = "Scene changed. Select the key again.";
        }
        if (!model.sceneError * !validTo) {
            model.sceneError = "Choose a frame from 1 to 120.";
        }
        if (!model.sceneError * (from - to)) {
            var source = model.exposure(track, from);
            var target = model.exposure(track, to);
            var frames = track[2];
            if (frames[source][0] - from) {
                model.sceneError = "Select a key to drag.";
            }
            if (!(from - 1) * !copy) {
                model.sceneError = "Hold Ctrl to copy the first key.";
            }
            if (!(frames[target][0] - to)) {
                model.sceneError = "Frame already has a key.";
            }
            if (!model.sceneError) {
                // EN: Copy the track and key shells. Artwork revisions are shared.
                // RU: Скопировать списки дорожки и ключа. Ревизии рисунка общие.
                var next = frames.slice();
                var key = next[source].slice();
                key[0] = to;
                var insert = target + 1;
                if (!copy) {
                    var removed = next.splice(source, 1);
                    if (Math.max(0, to - from)) {
                        insert = insert - 1;
                    }
                }
                var inserted = next.splice(insert, 0, key);
                var updated = model.replaceLayer(scene, layer, [track[0], track[1], next, track[3]]);
                var applied = model.adoptScene(updated, layer, to);
            }
        }
    };
};
