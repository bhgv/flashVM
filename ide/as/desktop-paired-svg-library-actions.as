// Copyright (c) 2026 bhgv
// EN: Add, place, update and remove definitions in the scene library.
// RU: Добавлять, размещать, обновлять и удалять определения библиотеки.


// EN: Build the library's ordered reducer for a model and its bounds helper.
// RU: Собрать обработчик очереди библиотеки для модели и расчёта рамок.
desktopSVGLibraryActions = function(model, bounds) {
    // EN: Place a new instance and select it, committing the library and layer together.
    // RU: Разместить экземпляр и выделить его, записав библиотеку и слой одной правкой.
    var place = function(scene, slot, replace) {
        var track = scene[0][model.layer];
        var asset = scene[1][slot - 1];
        if (!!asset * track[1]) {
            var art = asset[2];
            var x = 70;
            var y = 70;
            var width = 0;
            var height = 0;
            var name = "";
            if (!asset[1].indexOf("b")) {
                var fit = Math.min(1, 420 / art[1], 300 / art[2]);
                width = art[1] * fit;
                height = art[2] * fit;
            } else {
                var box = asset[3];
                if (asset[1].indexOf("g")) {
                    box = bounds(art);
                }
                width = box[2] - box[0];
                height = box[3] - box[1];
                x = box[0];
                y = box[1];
                if (replace) {
                    name = model.shapes[model.selected][6];
                } else {
                    x = x + 24;
                    y = y + 24;
                }
            }
            var list = model.shapes.slice();
            var index = replace * model.selected + !replace * list.length;
            var object = model.instance(slot, x, y, width, height, name);
            if (replace) {
                object[8] = model.shapes[model.selected][8];
            }
            var added = list.splice(index, !!replace, object);
            var next = model.changeExposure(scene, model.layer, model.frame, list);
            if (model.adoptScene(next, model.layer, model.frame)) {
                model.tool = 6;
                model.selected = index;
                var tagged = model.identify(list);
            }
        } else {
            model.sceneError = "Select a library entry and a visible layer.";
        }
    };

    // EN: Replace the active exposure with a linked instance of its artwork.
    // RU: Заменить действующую экспозицию экземпляром группы её компонентов.
    var group = function(scene, name) {
        var slot = model.freeSymbol(scene[1]);
        var track = scene[0][model.layer];
        if (slot * !!name * model.validObjectId(name) * !model.symbolIndex(scene[1], name) *
            track[1] * Math.max(0, model.shapes.length - 1)) {
            var asset = model.makeGroup(name, model.shapes);
            var box = asset[3];
            var library = scene[1].slice();
            library[slot - 1] = asset;
            var object = model.instance(slot, box[0], box[1], box[2] - box[0], box[3] - box[1], "");
            var next = model.changeExposure(model.sceneArtwork(scene, scene[0], library), model.layer, model.frame, [object]);
            if (model.adoptScene(next, model.layer, model.frame)) {
                model.tool = 6;
                model.selected = 0;
            }
        } else {
            model.sceneError = "Use an unused name and at least two objects on a visible layer.";
        }
    };

    return function(mode, argument, detail, scene) {
        var library = scene[1];
        var selected = model.shapes[model.selected];
        if (!mode.indexOf("place")) {
            var placed = place(scene, argument, false);
        }
        if (!mode.indexOf("groupDefine")) {
            var defined = group(scene, argument);
        }
        if (!mode.indexOf("define") + !mode.indexOf("import")) {
            var picture = !mode.indexOf("import");
            var slot = model.freeSymbol(library);
            var name = argument;
            if (picture * (!argument.length + !!model.symbolIndex(library, argument))) {
                name = "Image_" + slot;
                while (model.symbolIndex(library, name)) {
                    name = name + "_";
                }
            }
            var valid = slot * name.length * model.validObjectId(name) * !model.symbolIndex(library, name);
            if (valid * (picture + !!selected * !selected[7])) {
                var definition = [name, "v", selected];
                if (picture) {
                    model.identity = model.identity + 1;
                    definition = [name, "b", detail, model.identity];
                }
                var next = library.slice();
                next[slot - 1] = definition;
                var placed = place(model.sceneArtwork(scene, scene[0], next), slot, !picture);
            } else {
                model.sceneError = "Use an unused symbol name and select an editable path.";
            }
        }
        if (!mode.indexOf("update")) {
            var slot = argument;
            var asset = library[slot - 1];
            if (!!asset * !asset[1].indexOf("g") * model.shapes.length) {
                var next = library.slice();
                next[slot - 1] = model.makeGroup(asset[0], model.shapes);
                if (model.assetOrder(next, 0)) {
                    var derived = model.refreshInstances(model.sceneArtwork(scene, scene[0], next));
                    var applied = model.adoptScene(derived, model.layer, model.frame);
                } else {
                    model.sceneError = "Use artwork that does not contain this group.";
                }
            } else {
                if (!!asset * !asset[1].indexOf("v") * !!selected * !selected[7]) {
                    var next = library.slice();
                    next[slot - 1] = [asset[0], "v", selected];
                    var derived = model.refreshInstances(model.sceneArtwork(scene, scene[0], next));
                    var applied = model.adoptScene(derived, model.layer, model.frame);
                } else {
                    model.sceneError = "Select a vector symbol and an editable replacement path.";
                }
            }
        }
        if (!mode.indexOf("assetRemove") * !!library[argument - 1]) {
            if (!model.symbolReferenced(scene, argument)) {
                var next = library.slice();
                next[argument - 1] = false;
                var applied = model.adoptScene(model.sceneArtwork(scene, scene[0], next), model.layer, model.frame);
            } else {
                model.sceneError = "Remove the instances before deleting their definition.";
            }
        }
    };
};
