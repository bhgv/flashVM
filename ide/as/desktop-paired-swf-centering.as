// Copyright (c) 2026 bhgv
// EN: Center SWF MovieClip placements and frame a clip for independent testing.
// RU: Центрировать размещения MovieClip в SWF и вписывать клип при отдельной проверке.


// EN: Return registration helpers and a factory for export-local placement caches.
// RU: Вернуть функции регистрации и фабрику кэшей размещения для экспорта.
desktopSWFCentering = function() {
    // EN: Localize a child placement to its owning sprite's registration point.
    // RU: Перевести размещение дочерней фигуры в координаты регистрации спрайта.
    var localized = function(part, center) {
        if (center) {
            var value = part[1].slice();
            value[4] = value[4] - center[0];
            value[5] = value[5] - center[1];
            part[1] = value;
            part[3] = value.join(",");
        }
        return part;
    };


    // EN: Build one centered placer with its own wrapper and button caches.
    // RU: Подготовить центрирование с собственным кэшем обёрток и кнопок.
    var makePlace = function(model, library, records, definitions, create, emit, debugClips) {
        var sprites = [];
        var buttons = [];
        var unit = [1, 0, 0, 1, 0, 0];
        var spriteTag = records[1];
        var buttonTag = records[2];
        var artwork = definitions[0];
        var definition = definitions[1];

        // EN: Wrap a raw shape or bitmap with its center as the local origin, reusing equal variants.
        // RU: Обернуть контур или растр спрайтом с началом в центре и переиспользовать варианты.
        var registered = function(id, center) {
            var key = "sprite" + id + "|" + center.join(",");
            var sprite = sprites[key];
            if (!sprite) {
                sprite = create();
                sprites[key] = sprite;
                var child = localized([id, unit], center);
                var written = emit(spriteTag(sprite, [child]));
                if (debugClips) {
                    var saved = debugClips.push(sprite, "Graphics", "");
                }
            }
            return sprite;
        };


        // EN: Supply a named clip or a button as the root frame placement.
        // RU: Подготовить именованный клип или кнопку для корневого кадра.
        var placement = function(shape) {
            var registration = model.registration(shape, library);
            var center = registration[0];
            var asset = library[shape[7] - 1];
            var part = [];
            if (asset && asset[1].indexOf("g") == 0) {
                part = [definition(shape[7], center), registration[1]];
            } else {
                part = artwork(shape);
                if (part[0]) {
                    part[0] = registered(part[0], center);
                }
                part[1] = registration[1];
            }
            var id = part[0];
            if (id && shape[8]) {
                var hops = 0;
                if (shape[10]) {
                    hops = shape[10];
                }
                var key = "button_" + id + "_" + shape[8] + "_" + hops;
                var button = buttons[key];
                if (!button) {
                    button = create();
                    buttons[key] = button;
                    var written = emit(buttonTag(button, id, shape[8], hops));
                }
                part[0] = button;
            }
            var name = "";
            if (shape[6]) {
                name = shape[6];
            }
            var named = part.push(name, part[1].join(","));
            return part;
        };
        return placement;
    };


    // EN: Resolve an explicit instance center or the default center of this library definition.
    // RU: Найти переданный центр экземпляра или середину рамки определения библиотеки.
    var centerOf = function(asset, center) {
        if (!center) {
            var box = asset[3];
            center = [(box[0] + box[2]) / 2, (box[1] + box[3]) / 2];
        }
        return center;
    };


    // EN: Frame the selected clip on a centered test stage while its own actions run inside it.
    // RU: Вписать выбранный клип в центр сцены проверки, выполняя его код внутри клипа.
    var testPlacement = function(asset, id, point) {
        var box = asset[3];
        var scale = Math.min(1, 960 / Math.max(1, box[2] - box[0]), 560 / Math.max(1, box[3] - box[1]));
        var x = 500 + scale * (point[0] - (box[0] + box[2]) / 2);
        var y = 300 + scale * (point[1] - (box[1] + box[3]) / 2);
        return [id, [scale, 0, 0, scale, x, y]];
    };

    return [localized, makePlace, centerOf, testPlacement];
};
