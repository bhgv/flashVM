// Copyright (c) 2026 bhgv
// EN: Maintain independent symbol editing scopes over one immutable document.
// RU: Поддерживать независимые области правки символов в общем документе.


// EN: Install scope entry, exit and checked commits on the worker model.
// RU: Подключить вход, выход и проверяемую запись областей в потоке.
desktopSVGSymbolEdit = function(model) {
    // EN: Enter a vector definition at its first key and remember the previous cursor.
    // RU: Открыть векторное определение с первого ключа и запомнить прошлый курсор.
    model.openSymbol = function(slot) {
        var root = model.rootScene();
        var entry = root[1][slot - 1];
        var trail = model.symbolParents;
        var cyclic = !(model.symbolSlot - slot);
        var at = 0;
        while (!cyclic * Math.max(0, trail.length - at)) {
            cyclic = !(trail[at][0] - slot);
            at = at + 1;
        }
        if (!!entry * !!entry[1].indexOf("b") * !cyclic) {
            var parents = trail.slice();
            var kept = parents.push([model.symbolSlot, model.layer, model.frame]);
            model.symbolParents = parents;
            model.symbolSlot = slot;
            model.scene = root;
            var shown = model.seek(model.sceneValue(), 0, 1);
        } else {
            model.sceneError = "Choose a vector definition outside the current edit path.";
        }
    };


    // EN: Restore the enclosing timeline's layer and playhead.
    // RU: Восстановить слой и курсор содержащего таймлайна.
    model.leaveSymbol = function() {
        if (model.symbolSlot) {
            var trail = model.symbolParents.slice();
            var parent = trail.pop();
            model.symbolParents = trail;
            model.symbolSlot = parent[0];
            var scene = model.sceneValue();
            var layer = Math.min(parent[1], scene[0].length - 1);
            var sought = model.seek(scene, layer, parent[2]);
        }
    };


    // EN: Repack the active scope into its slot while retaining the shared library.
    // RU: Записать активную область в её запись с сохранением общей библиотеки.
    var documentWithScope = function(scope) {
        var root = scope;
        var slot = model.symbolSlot;
        if (slot) {
            var original = model.rootScene();
            var library = scope[1].slice();
            var entry = library[slot - 1];
            var next = false;
            if (entry[4]) {
                next = model.withClipTimeline(entry, scope);
            } else {
                var track = scope[0][0];
                var shapes = track[2][0][1];
                var singleFrame = !(scope[0].length - 1) * !(track[2].length - 1) *
                    !scope[2].length * !scope[3].length * !scope[4][1] * track[1] * !track[3];
                if (singleFrame) {
                    if (!(shapes.length - 1) * !shapes[0][7] * !shapes[0][8] * !entry[1].indexOf("v")) {
                        next = [entry[0], "v", shapes[0]];
                    } else {
                        next = [entry[0], "g", shapes, model.groupBounds(shapes)];
                    }
                } else {
                    model.sceneError = "A MovieClip has its own layers and frames.";
                }
            }
            root = false;
            if (next) {
                library[slot - 1] = next;
                root = model.sceneArtwork(original, original[0], library);
            }
        }
        return root;
    };


    // EN: Check both the edited scope and its enclosing document before a revision is admitted.
    // RU: Проверить правку области и содержащего документа перед записью ревизии.
    model.checkedDocument = function(scope) {
        var root = documentWithScope(scope);
        if (!!root * !model.sceneFits(root)) {
            root = false;
        }
        if (!root * !model.sceneError) {
            model.sceneError = "Scene capacity reached.";
        }
        return root;
    };


    // EN: Apply a library-wide transaction while keeping the current editing cursor.
    // RU: Применить общую правку библиотеки без смены текущего курсора.
    model.adoptDocument = function(root) {
        var allowed = model.sceneFits(root);
        if (allowed) {
            var saved = model.remember();
            model.scene = root;
            var scope = model.sceneValue();
            var shown = model.seek(scope, model.layer, model.frame);
        } else {
            if (!model.sceneError) {
                model.sceneError = "Scene capacity reached.";
            }
        }
        return allowed;
    };
};
