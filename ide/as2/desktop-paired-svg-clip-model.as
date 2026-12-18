// Copyright (c) 2026 bhgv
// EN: Create linked MovieClip definitions from a selection in the SVG worker.
// RU: Создавать определения MovieClip из выделения в потоке SVG.


// EN: Install clip identity, registration and source transactions on model.
// RU: Подключить к модели идентичность, точку регистрации и правки кода клипов.
desktopSVGClipModel = function(model, transform, point) {
    // EN: Find a one-based slot by its exact, case-sensitive export ID.
    // RU: Найти номер записи по точному регистрозависимому ID экспорта.
    model.clipLinkIndex = function(library, id) {
        var index = 0;
        var found = 0;
        while (!found * Math.max(0, library.length - index)) {
            var info = library[index][4];
            if (!!info * !(info[1].length - id.length) * !info[1].indexOf(id)) {
                found = index + 1;
            }
            index = index + 1;
        }
        return found;
    };


    // EN: Reserve the next MovieClip number and a free initial name and ID.
    // slot numbers can be reused, but open source windows use this serial.
    // RU: Выдать следующий номер MovieClip со свободными именем и ID.
    // Номер записи может использоваться снова. Окно кода привязано к серийному номеру.
    model.newClipInfo = function(library) {
        model.clipSerial = model.clipSerial + 1;
        var name = "MovieClip" + model.clipSerial;
        while (model.symbolIndex(library, name) + model.clipLinkIndex(library, name)) {
            model.clipSerial = model.clipSerial + 1;
            name = "MovieClip" + model.clipSerial;
        }
        return [model.clipSerial, name, ""];
    };


    // EN: Replace the selected paths with one instance, preserving its custom pivot and depth.
    // RU: Заменить выделенные контуры одним экземпляром, сохранив настроенный центр и глубину.
    model.groupMovieClip = function(scene) {
        var selected = model.picked();
        var library = scene[1];
        var existing = model.shapes[model.selected][7];
        var result = 0;
        if (!(selected.length - 1) * !!library[existing - 1][4]) {
            result = existing;
        } else {
            var slot = model.freeSymbol(library);
            if (selected.length * slot * scene[0][model.layer][1] * !model.locked()) {
                var box = model.selectionBounds(selected);
                var width = Math.max(1, box[2] - box[0]);
                var height = Math.max(1, box[3] - box[1]);
                var info = model.newClipInfo(library);
                var name = "";
                if (!(selected.length - 1)) {
                    name = model.shapes[model.selected][6];
                }
                var instance = model.instance(slot, box[0], box[1], width, height, name);
                if (!(selected.length - 1) * !!model.shapes[model.selected][11]) {
                    instance[11] = model.shapes[model.selected][11];
                }
                var origin = [instance[3][0][1], instance[3][0][2]];
                var parts = [];
                var list = [];
                var at = 0;
                var index = 0;
                var lifted = 0;
                var links = false;
                while (Math.max(0, model.shapes.length - at)) {
                    var shape = model.shapes[at];
                    if (model.selectionIndex(selected, at) + 1) {
                        var edit = [shape, origin, 1, [0, 0], [0, 0], 0, 0, selected];
                        var child = transform(edit, [0, 0], point, []);
                        if (child[8]) {
                            links = true;
                            var hops = 0;
                            if (child[10]) {
                                hops = child[10];
                            }
                            if (!hops) {
                                lifted = Math.max(lifted, child[8]);
                            }
                            child[10] = 0 - 1;
                            if (model.symbolSlot * Math.max(0, hops + 1)) {
                                child[10] = hops + 1;
                            }
                        }
                        var included = parts.push(child);
                        index = list.length;
                    } else {
                        var kept = list.push(shape);
                    }
                    at = at + 1;
                }
                var tagged = model.identify(parts);
                var placed = list.splice(index, 0, instance);
                var next = library.slice();
                var entry = [info[1], "g", parts, [0, 0, width, height], info];
                if (links) {
                    entry = model.withClipTimeline(entry, model.assetScene(entry, next, model.movieTiming(scene)[0]));
                }
                next[slot - 1] = entry;
                var artwork = model.sceneArtwork(scene, scene[0], next);
                if (lifted) {
                    var timing = model.movieTiming(scene);
                    artwork[4] = [timing[0], Math.max(timing[1], lifted)];
                }
                var revision = model.changeExposure(artwork, model.layer, model.frame, list);
                if (model.adoptScene(revision, model.layer, model.frame)) {
                    model.tool = 6;
                    model.select([index]);
                    result = slot;
                }
            } else {
                model.sceneError = "Select artwork on an unlocked visible layer and keep a free library slot.";
            }
        }
        return result;
    };
};
