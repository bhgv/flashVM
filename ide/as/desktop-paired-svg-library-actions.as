// Copyright (c) 2026 bhgv
// EN: Add, place, update and remove definitions in the scene library.
// RU: Добавлять, размещать, обновлять и удалять определения библиотеки.


// EN: Build the library's ordered reducer for a model and its bounds helper.
// RU: Собрать обработчик очереди библиотеки для модели и расчёта рамок.
desktopSVGLibraryActions = function(model, bounds, makePlacement) {
    var placement = makePlacement(model, bounds);
    var place = placement[0];
    var group = placement[1];

    return function(mode, argument, detail, scene) {
        var library = scene[1];
        var selected = model.shapes[model.selected];
        if (!mode.indexOf("place")) {
            var placed = place(scene, argument, false);
        }
        if (!mode.indexOf("groupDefine")) {
            var defined = group(scene, argument);
        }
        if ((!mode.indexOf("define") + !mode.indexOf("import")) * !model.symbolSlot * !model.locked()) {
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
                var updated = model.makeGroup(asset[0], model.shapes);
                if (asset[4]) {
                    var scope = model.assetScene(asset, library, 12);
                    var exposure = model.changeExposure(scope, 0, 1, model.shapes.slice());
                    updated = model.withClipTimeline(asset, exposure);
                }
                next[slot - 1] = updated;
                if (model.assetOrder(next, 0)) {
                    var root = model.rootScene();
                    var derived = model.refreshInstances(model.sceneArtwork(root, root[0], next));
                    var applied = model.adoptDocument(derived);
                } else {
                    model.sceneError = "Use artwork that does not contain this group.";
                }
            } else {
                if (!!asset * !asset[1].indexOf("v") * !!selected * !selected[7]) {
                    var next = library.slice();
                    next[slot - 1] = [asset[0], "v", selected];
                    var root = model.rootScene();
                    var derived = model.refreshInstances(model.sceneArtwork(root, root[0], next));
                    var applied = model.adoptDocument(derived);
                } else {
                    model.sceneError = "Select a vector symbol and an editable replacement path.";
                }
            }
        }
        if (!mode.indexOf("assetRemove") * !!library[argument - 1]) {
            var root = model.rootScene();
            if (!model.symbolReferenced(root, argument) * !!(model.symbolSlot - argument)) {
                var next = library.slice();
                next[argument - 1] = false;
                var applied = model.adoptDocument(model.sceneArtwork(root, root[0], next));
            } else {
                model.sceneError = "Remove the instances before deleting their definition.";
            }
        }
    };
};
