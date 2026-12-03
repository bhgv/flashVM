// Copyright (c) 2026 bhgv
// EN: Copy paths with their referenced library definitions between SVG panes.
// RU: Копировать контуры вместе с определениями библиотеки между SVG-панелями.


// EN: Install clipboard routines on the worker model. The channel copies
// geometry and encoded assets. Display objects belong to the receiving owner.
// RU: Подключить буфер к модели потока. Канал копирует геометрию и данные
// ресурса. Объекты отображения создаёт получатель.
desktopSVGClipboardModel = function(model, encode) {
    var read = model.sceneFile[0];
    var write = model.sceneFile[1];
    var same = function(a, b) {
        return !(a.length - b.length) * !a.indexOf(b);
    };

    // EN: Encode the selection and only its dependencies as copied SVG metadata.
    // RU: Записать выделенное и только его зависимости в скопированные метаданные.
    model.copyObject = function() {
        var object = model.shapes[model.selected];
        var result = false;
        if (object) {
            var library = [];
            if (object[7]) {
                var previous = model.scene[1];
                var order = model.assetOrder(previous, object[7]);
                var at = 0;
                while (Math.max(0, order.length - at)) {
                    var slot = order[at];
                    library[slot - 1] = previous[slot - 1];
                    at = at + 1;
                }
            }
            result = write([[["Clipboard", true, [[1, [object]]]]], library, [], []], true);
        }
        return result;
    };

    // EN: Compare canonical geometry and resolved references without render IDs.
    // RU: Сравнить геометрию и разрешённые ссылки без ID отображения.
    var samePath = function(a, b) {
        var link = true;
        if (!!a[7] + !!b[7]) {
            link = !(a[7] - b[7]);
        }
        return link * !(a[0] - b[0]) * !(a[1] - b[1]) * !(a[2] - b[2]) *
            same(a[4], b[4]) * same("" + a[6], "" + b[6]) *
            same("" + a[9], "" + b[9]) * same(encode(a[3]), encode(b[3]));
    };

    // EN: Reuse an identical definition and preserve a different same-named asset.
    // RU: Использовать тождественное определение, сохранив другой одноимённый ресурс.
    var equal = function(a, b) {
        var result = false;
        if (same(a[1], b[1])) {
            if (!a[1].indexOf("b")) {
                result = same(a[2][3], b[2][3]);
            } else {
                if (!a[1].indexOf("g")) {
                    result = !(a[2].length - b[2].length) * model.sameClipEntry(a, b);
                    var at = 0;
                    while (result * Math.max(0, a[2].length - at)) {
                        result = samePath(a[2][at], b[2][at]);
                        at = at + 1;
                    }
                } else {
                    result = samePath(a[2], b[2]);
                }
            }
        }
        return result;
    };

    // EN: Admit a copied definition to a private candidate library, reusing matches.
    // RU: Добавить скопированное определение в частную библиотеку, используя совпадения.
    var admit = function(library, asset) {
        var name = asset[0];
        var slot = model.symbolIndex(library, name);
        var retained = false;
        if (slot) {
            retained = equal(library[slot - 1], asset);
        }
        if (!retained) {
            if (slot) {
                var prefix = name.substr(0, 55) + "_copy";
                var copy = 1;
                name = prefix + copy;
                while (model.symbolIndex(library, name)) {
                    copy = copy + 1;
                    name = prefix + copy;
                }
            }
            slot = model.freeSymbol(library);
            if (slot) {
                var entry = asset.slice();
                entry[0] = name;
                if (asset[4]) {
                    entry[4] = model.copyClipInfo(library, asset[4]);
                }
                if (!asset[1].indexOf("b")) {
                    model.identity = model.identity + 1;
                    entry[3] = model.identity;
                }
                if (!asset[1].indexOf("v")) {
                    var shape = asset[2].slice();
                    shape[5] = 0;
                    var tagged = model.identify([shape]);
                    entry[2] = shape;
                }
                library[slot - 1] = entry;
            }
        }
        return slot;
    };

    // EN: Resolve copied group references in the receiving library's slot space.
    // RU: Перенести ссылки скопированных групп в нумерацию принимающей библиотеки.
    var admitBundle = function(library, source, root) {
        var mapped = [];
        var slot = 1;
        var at = 0;
        var dependencies = model.assetOrder(source, root);
        while (slot * Math.max(0, dependencies.length - at)) {
            var original = dependencies[at];
            var asset = source[original - 1];
            if (!asset[1].indexOf("g")) {
                var shapes = [];
                var index = 0;
                while (Math.max(0, asset[2].length - index)) {
                    var shape = asset[2][index].slice();
                    if (shape[7]) {
                        shape[7] = mapped[shape[7]];
                    }
                    shape[5] = 0;
                    var added = shapes.push(shape);
                    index = index + 1;
                }
                var tagged = model.identify(shapes);
                asset = asset.slice();
                asset[2] = shapes;
            }
            slot = admit(library, asset);
            mapped[original] = slot;
            at = at + 1;
        }
        return slot;
    };

    // EN: Paste one copied object, including admission of any definition in the
    // same document revision. A cross-layer conflict clears the pasted ID.
    // RU: Вставить объект и его определение одной ревизией. При конфликте
    // ID в другом слое имя вставленной копии очищается.
    model.pasteObject = function(clip) {
        var copied = read(clip);
        if (!!copied * !model.locked()) {
            var object = copied[0][0][2][0][1][0].slice();
            object[5] = 0;
            var list = model.shapes.slice();
            var target = list.length;
            if (model.selected + 1) {
                target = model.selected;
            }
            if (model.hasObjectId(object[6], model.selected) +
                model.otherLayerId(model.scene, model.layer, object[6])) {
                object[6] = "";
            }
            var added = list.splice(target, !!(model.selected + 1), object);
            if (!object[7] * !object[8]) {
                var committed = model.commit(list);
            } else {
                var scene = model.sceneValue();
                var library = scene[1].slice();
                var ready = true;
                if (object[7]) {
                    var slot = admitBundle(library, copied[1], object[7]);
                    object[7] = slot;
                    ready = !!slot;
                }
                if (ready * !model.symbolSlot) {
                    var changed = model.changeExposure(model.sceneArtwork(scene, scene[0], library),
                        model.layer, model.frame, list);
                    if (model.adoptScene(changed, model.layer, model.frame)) {
                        model.selected = target;
                        var tagged = model.identify(list);
                    }
                } else {
                    model.sceneError = "Library capacity reached.";
                }
            }
        }
    };
};
