// Copyright (c) 2026 bhgv
// EN: Copy paths with their referenced library definitions between SVG panes.
// RU: Копировать контуры вместе с определениями библиотеки между SVG-панелями.


// EN: Install clipboard routines on the worker model. The channel copies
// geometry and encoded assets. Display objects belong to the receiving owner.
// RU: Подключить буфер к модели потока. Канал копирует геометрию и данные
// ресурса. Объекты отображения создаёт получатель.
desktopSVGClipboardModel = function(model, encode) {
    var same = function(a, b) {
        return !(a.length - b.length) * !a.indexOf(b);
    };

    // EN: Return the current selected path and its optional library content.
    // RU: Вернуть выбранный контур и его необязательное содержимое библиотеки.
    model.copyObject = function() {
        var object = model.shapes[model.selected];
        var result = false;
        if (object) {
            var asset = false;
            if (object[7]) {
                asset = model.scene[1][object[7] - 1];
            }
            result = [object.slice(), asset];
        }
        return result;
    };

    // EN: Reuse an identical definition and preserve a different same-named asset.
    // RU: Использовать тождественное определение, сохранив другой одноимённый ресурс.
    var equal = function(a, b) {
        var result = false;
        if (same(a[1], b[1])) {
            if (!a[1].indexOf("b")) {
                result = same(a[2][3], b[2][3]);
            } else {
                var source = a[2];
                var next = b[2];
                result = !(source[0] - next[0]) * !(source[1] - next[1]) * !(source[2] - next[2]) *
                    same(source[4], next[4]) * same(encode(source[3]), encode(next[3]));
            }
        }
        return result;
    };

    // EN: Paste one copied object, including admission of any definition in the
    // same document revision. A cross-layer conflict clears the pasted ID.
    // RU: Вставить объект и его определение одной ревизией. При конфликте
    // ID в другом слое имя вставленной копии очищается.
    model.pasteObject = function(clip) {
        if (clip) {
            var object = clip[0].slice();
            object[5] = 0;
            var asset = clip[1];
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
            if (!asset) {
                var committed = model.commit(list);
            } else {
                var scene = model.sceneValue();
                var library = scene[1].slice();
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
                        model.identity = model.identity + 1;
                        library[slot - 1] = [name, asset[1], asset[2], model.identity];
                    }
                }
                if (slot) {
                    object[7] = slot;
                    var changed = model.changeExposure([scene[0], library], model.layer, model.frame, list);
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
