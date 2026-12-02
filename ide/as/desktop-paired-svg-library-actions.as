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
                var box = bounds(art);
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

    return function(mode, argument, detail, scene) {
        var library = scene[1];
        var selected = model.shapes[model.selected];
        if (!mode.indexOf("place")) {
            var placed = place(scene, argument, false);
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
                var placed = place([scene[0], next], slot, !picture);
            } else {
                model.sceneError = "Use an unused symbol name and select an editable path.";
            }
        }
        if (!mode.indexOf("update")) {
            var slot = argument;
            var asset = library[slot - 1];
            if (!!asset * !!asset[1].indexOf("b") * !!selected * !selected[7]) {
                var next = library.slice();
                next[slot - 1] = [asset[0], "v", selected];
                var derived = model.refreshInstances([scene[0], next], slot);
                var applied = model.adoptScene(derived, model.layer, model.frame);
            } else {
                model.sceneError = "Select a vector symbol and an editable replacement path.";
            }
        }
        if (!mode.indexOf("assetRemove") * !!library[argument - 1]) {
            if (!model.symbolReferenced(scene, argument)) {
                var next = library.slice();
                next[argument - 1] = false;
                var applied = model.adoptScene([scene[0], next], model.layer, model.frame);
            } else {
                model.sceneError = "Remove the instances before deleting their definition.";
            }
        }
    };
};
