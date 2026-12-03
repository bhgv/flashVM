// Copyright (c) 2026 bhgv
// EN: Place shared library content inside ordinary editable transform bounds.
// RU: Размещать общее содержимое библиотеки внутри редактируемой рамки.


// EN: Install placement and library helpers on the worker model. Bounds is a
// copied function for the control-point box of one immutable path.
// RU: Подключить размещение и библиотеку к модели. Bounds вычисляет рамку контура.
desktopSVGSymbols = function(model, bounds) {
    // EN: Create one independently transformable reference to a library slot.
    // RU: Создать независимо изменяемый экземпляр записи библиотеки.
    model.instance = function(id, x, y, width, height, name) {
        width = Math.min(1000, Math.max(1, Math.round(width)));
        height = Math.min(600, Math.max(1, Math.round(height)));
        x = Math.min(1000 - width, Math.max(0, Math.round(x)));
        y = Math.min(600 - height, Math.max(0, Math.round(y)));
        var quad = [[0, x, y], [1, x + width, y], [1, x + width, y + height], [1, x, y + height], [4, 0, 0]];
        return [2581959, 1, 0, quad, "", 0, name, id];
    };

    // EN: Recover the definition-local to page transform from a placed quad.
    // RU: Вычислить преобразование из координат определения по рамке экземпляра.
    model.describeInstance = function(shape, library) {
        var asset = library[shape[7] - 1];
        var bitmap = !asset[1].indexOf("b");
        var group = !asset[1].indexOf("g");
        var source = asset[2];
        var box = [0, 0, source[1], source[2]];
        if (!bitmap) {
            if (group) {
                box = asset[3];
            } else {
                box = bounds(source);
            }
        }
        var width = Math.max(1, box[2] - box[0]);
        var height = Math.max(1, box[3] - box[1]);
        var nodes = shape[3];
        var x = nodes[0][1];
        var y = nodes[0][2];
        var a = (nodes[1][1] - x) / width;
        var b = (nodes[1][2] - y) / width;
        var c = (nodes[3][1] - x) / height;
        var d = (nodes[3][2] - y) / height;
        var matrix = [a, b, c, d, x - a * box[0] - c * box[1], y - b * box[0] - d * box[1]];
        return [source, matrix, bitmap + 2 * group];
    };

    // EN: Return a free one-based library slot, including permitted reuse after removal.
    // RU: Найти свободный слот библиотеки, включая ранее удалённую запись.
    model.freeSymbol = function(library) {
        var index = 0;
        while (Math.max(0, library.length - index) * !!library[index]) {
            index = index + 1;
        }
        return (index + 1) * !Math.max(0, index - 15);
    };

    // EN: Find a named definition so updates and placements keep one shared identity.
    // RU: Найти именованное определение для обновления и размещения экземпляров.
    model.symbolIndex = function(library, name) {
        var index = 0;
        var found = 0;
        while (!found * Math.max(0, library.length - index)) {
            var asset = library[index];
            if (!!asset * !(asset[0].length - name.length) * !asset[0].indexOf(name)) {
                found = index + 1;
            }
            index = index + 1;
        }
        return found;
    };

    // EN: Check if any keyed exposure still refers to the library slot.
    // RU: Проверить, остались ли в ключах ссылки на запись библиотеки.
    model.symbolReferenced = function(scene, slot) {
        var layer = 0;
        var used = false;
        var index = 0;
        var library = scene[1];
        while (!used * Math.max(0, library.length - index)) {
            var asset = library[index];
            if (!!asset * !asset[1].indexOf("g")) {
                var at = 0;
                while (!used * Math.max(0, asset[2].length - at)) {
                    var reference = asset[2][at][7];
                    used = !!reference * !(reference - slot);
                    at = at + 1;
                }
            }
            index = index + 1;
        }
        while (!used * Math.max(0, scene[0].length - layer)) {
            var keys = scene[0][layer][2];
            var key = 0;
            while (!used * Math.max(0, keys.length - key)) {
                var shapes = keys[key][1];
                var at = 0;
                while (!used * Math.max(0, shapes.length - at)) {
                    var reference = shapes[at][7];
                    used = !!reference * !(reference - slot);
                    at = at + 1;
                }
                key = key + 1;
            }
            layer = layer + 1;
        }
        return used;
    };

    // EN: Invalidate affected render identities across all keyframes on an edit
    // to the shared definition. Existing Undo entries keep the original paths.
    // RU: Обновить ID отображения во всех ключах при правке общего определения.
    // История Undo сохраняет исходные контуры.
    model.refreshInstances = function(scene) {
        var layers = [];
        var layer = 0;
        while (Math.max(0, scene[0].length - layer)) {
            var track = scene[0][layer];
            var keys = [];
            var key = 0;
            while (Math.max(0, track[2].length - key)) {
                var frame = track[2][key];
                var shapes = frame[1].slice();
                var at = 0;
                while (Math.max(0, shapes.length - at)) {
                    if (shapes[at][7]) {
                        var shape = shapes[at].slice();
                        shape[5] = 0;
                        shapes[at] = shape;
                    }
                    at = at + 1;
                }
                var tagged = model.identify(shapes);
                var kept = keys.push([frame[0], shapes, frame[2]]);
                key = key + 1;
            }
            var kept = layers.push([track[0], track[1], keys, track[3]]);
            layer = layer + 1;
        }
        return model.sceneArtwork(scene, layers, scene[1]);
    };
};
