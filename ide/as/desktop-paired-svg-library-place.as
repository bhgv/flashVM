// Copyright (c) 2026 bhgv
// EN: Place library instances and replace artwork with group instances.
// RU: Размещать экземпляры библиотеки и собирать рисунки в группы.


// EN: Return placement and grouping transactions for this document.
// RU: Вернуть операции размещения и группировки для документа.
desktopSVGLibraryPlace = function(model, bounds) {
    // EN: Place a new instance and select it, committing the library and layer together.
    // RU: Разместить экземпляр и выделить его, записав библиотеку и слой одной правкой.
    var place = function(scene, slot, replace) {
        var track = scene[0][model.layer];
        var asset = scene[1][slot - 1];
        if (!!asset * (track[1] + !!model.symbolSlot) * !model.locked()) {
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
            var applied = false;
            if (model.symbolSlot) {
                applied = model.commit(list);
            } else {
                var next = model.changeExposure(scene, model.layer, model.frame, list);
                applied = model.adoptScene(next, model.layer, model.frame);
            }
            if (applied) {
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
            track[1] * !model.locked() * !model.symbolSlot * Math.max(0, model.shapes.length - 1)) {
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

    return [place, group];
};
