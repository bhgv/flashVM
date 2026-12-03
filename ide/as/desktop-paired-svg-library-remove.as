// Copyright (c) 2026 bhgv
// EN: Query and remove library references in one document revision.
// RU: Находить и удалять ссылки библиотеки одной ревизией документа.


// EN: Install inspected deletion on the model owning all timeline scopes.
// RU: Подключить проверяемое удаление к модели всех областей таймлайна.
desktopSVGLibraryRemove = function(model) {
    // EN: Count placements of slot in the borrowed key or static group.
    // RU: Подсчитать экземпляры записи в заимствованном ключе или группе.
    var countIn = function(shapes, slot) {
        var count = 0;
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var reference = shapes[at][7];
            count = count + !!reference * !(reference - slot);
            at = at + 1;
        }
        return count;
    };

    // EN: Append [scope, layer, frame, count] for each referencing key.
    // RU: Добавить [область, слой, кадр, количество] для каждого ключа со ссылками.
    var collect = function(layers, title, slot, uses) {
        var layer = 0;
        while (Math.max(0, layers.length - layer)) {
            var track = layers[layer];
            var keys = track[2];
            var at = 0;
            while (Math.max(0, keys.length - at)) {
                var key = keys[at];
                var count = countIn(key[1], slot);
                if (count) {
                    var found = uses.push([title, track[0], key[0], count]);
                }
                at = at + 1;
            }
            layer = layer + 1;
        }
    };

    // EN: Count document references across the stage and every reusable definition.
    // RU: Посчитать ссылки на сцене и во всех повторно используемых определениях.
    model.assetUsages = function(root, slot) {
        var uses = [];
        var gathered = collect(root[0], "Stage", slot, uses);
        var library = root[1];
        var at = 0;
        while (Math.max(0, library.length - at)) {
            var asset = library[at];
            if (!!asset * !asset[1].indexOf("g")) {
                if (asset[5]) {
                    var gathered = collect(asset[5][0], asset[0], slot, uses);
                } else {
                    var count = countIn(asset[2], slot);
                    if (count) {
                        var found = uses.push([asset[0], "", 0, count]);
                    }
                }
            }
            at = at + 1;
        }
        return uses;
    };

    // EN: Respond with display name, exact revision and serial, and all structural references.
    // RU: Вернуть имя, точную ревизию, номер и все структурные ссылки.
    model.clipDeletePlan = function(slot) {
        var root = model.rootScene();
        var entry = root[1][slot - 1];
        var plan = false;
        if (entry[4]) {
            var blocked = !(model.symbolSlot - slot);
            var parents = model.symbolParents;
            var at = 0;
            while (!blocked * Math.max(0, parents.length - at)) {
                blocked = !(parents[at][0] - slot);
                at = at + 1;
            }
            plan = [entry[0], model.change, entry[4][0], model.assetUsages(root, slot), blocked];
        }
        return plan;
    };

    // EN: Return an immutable copy with only references to slot removed.
    // RU: Вернуть копию без ссылок на выбранную запись.
    var strip = function(shapes, slot) {
        var result = [];
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var shape = shapes[at];
            if (!(!!shape[7] * !(shape[7] - slot))) {
                var kept = result.push(shape);
            }
            at = at + 1;
        }
        return result;
    };

    // EN: Preserve every layer and key flag while removing placements from affected keys.
    // RU: Сохранить слои и флаги ключей при удалении экземпляров из затронутых ключей.
    var stripLayers = function(layers, slot) {
        var result = layers.slice();
        var layer = 0;
        while (Math.max(0, layers.length - layer)) {
            var track = layers[layer];
            var keys = track[2].slice();
            var at = 0;
            while (Math.max(0, keys.length - at)) {
                var key = keys[at];
                if (countIn(key[1], slot)) {
                    keys[at] = [key[0], strip(key[1], slot), key[2]];
                }
                at = at + 1;
            }
            result[layer] = [track[0], track[1], keys, track[3]];
            layer = layer + 1;
        }
        return result;
    };

    // EN: Remove exactly the reviewed definition and usages, or refuse a stale review.
    // RU: Удалить проверенное определение и его экземпляры либо отклонить устаревший запрос.
    model.removeMovieClip = function(slot, revision, serial) {
        var plan = model.clipDeletePlan(slot);
        if (!!plan * !plan[4] * !(plan[1] - revision) * !(plan[2] - serial)) {
            var root = model.rootScene();
            var library = root[1].slice();
            library[slot - 1] = false;
            var at = 0;
            while (Math.max(0, library.length - at)) {
                var asset = library[at];
                if (!!asset * !asset[1].indexOf("g")) {
                    if (asset[5]) {
                        var scope = model.assetScene(asset, library, 12);
                        scope[0] = stripLayers(scope[0], slot);
                        library[at] = model.withClipTimeline(asset, scope);
                    } else {
                        if (countIn(asset[2], slot)) {
                            var remaining = strip(asset[2], slot);
                            var next = asset.slice();
                            next[2] = remaining;
                            if (!asset[4]) {
                                next[3] = model.groupBounds(remaining);
                            }
                            library[at] = next;
                        }
                    }
                }
                at = at + 1;
            }
            var next = model.sceneArtwork(root, stripLayers(root[0], slot), library);
            var applied = model.adoptDocument(model.refreshInstances(next));
        } else {
            model.sceneError = "The scene changed. Review the current references before deleting.";
        }
    };
};
