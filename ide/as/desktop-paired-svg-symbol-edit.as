// Copyright (c) 2026 bhgv
// EN: Edit library vector definitions on the owning drawing surface.
// RU: Редактировать векторные определения библиотеки на листе владельца.


// EN: Install entry and checked commits for the selected symbol slot.
// RU: Подключить вход и проверяемую запись выбранного символа.
desktopSVGSymbolEdit = function(model) {
    // EN: Show the definition's own coordinate space in this pane.
    // RU: Показать собственные координаты определения в этой панели.
    model.openSymbol = function(scene, slot) {
        var entry = scene[1][slot - 1];
        if (!!entry * !!entry[1].indexOf("b")) {
            model.scene = scene;
            model.symbolSlot = slot;
            var shapes = entry[2];
            if (!entry[1].indexOf("v")) {
                shapes = [entry[2]];
            }
            model.shapes = shapes;
            model.projected = false;
            model.select([]);
            var tagged = model.identify(shapes);
        } else {
            model.sceneError = "Choose a vector symbol or group.";
        }
    };


    // EN: Preserve the library DAG and update dependent placements atomically.
    // RU: Сохранить ацикличность библиотеки и атомарно обновить экземпляры.
    model.commitSymbol = function(shapes) {
        var slot = model.symbolSlot;
        var scene = model.scene;
        var library = scene[1].slice();
        var entry = library[slot - 1];
        var allowed = false;
        if (shapes.length) {
            var next = [entry[0], "v", shapes[0]];
            if (!!entry[1].indexOf("v") + Math.max(0, shapes.length - 1) + !!shapes[0][7]) {
                next = model.makeGroup(entry[0], shapes);
            }
            if (entry[4]) {
                next = [entry[0], "g", shapes, entry[3], entry[4]];
            }
            library[slot - 1] = next;
            if (model.assetOrder(library, 0)) {
                var scene = model.refreshInstances(model.sceneArtwork(scene, scene[0], library));
                allowed = model.sceneFits(scene);
                if (allowed) {
                    var saved = model.remember();
                    var tagged = model.identify(shapes);
                    model.scene = scene;
                    model.shapes = shapes;
                    model.projected = false;
                }
            }
        }
        if (!allowed) {
            model.sceneError = "Keep a nonempty definition without circular references.";
        }
        return allowed;
    };
};
