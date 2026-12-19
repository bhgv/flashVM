// Copyright (c) 2026 bhgv
// EN: Match and copy script-bearing library entries in the receiving document.
// RU: Сопоставлять и копировать записи с кодом в принимающем документе.


// EN: Install clip metadata comparison and allocation on the private model.
// RU: Подключить к модели сравнение и выдачу метаданных клипов.
desktopSVGClipClipboard = function(model, encode) {
    // EN: Compare the exact strings of a copied timeline field.
    // RU: Сравнить точные строки поля скопированного таймлайна.
    var same = function(left, right) {
        return !(left.length - right.length) * !left.indexOf(right);
    };

    // EN: Compare all coordinates and library links in matching track exposures.
    // RU: Сравнить координаты и ссылки в соответствующих экспозициях дорожек.
    var equalKeys = function(left, right, pathEqual) {
        var matched = !(left.length - right.length);
        var at = 0;
        while (matched * Math.max(0, left.length - at)) {
            var a = left[at];
            var b = right[at];
            matched = !(a[0] - b[0]) * !(model.keyFlags(a) - model.keyFlags(b)) * !(a[1].length - b[1].length);
            var item = 0;
            while (matched * Math.max(0, a[1].length - item)) {
                matched = pathEqual(a[1][item], b[1][item]);
                item = item + 1;
            }
            at = at + 1;
        }
        return matched;
    };

    // EN: Compare canonical geometry and resolved references without render IDs.
    // RU: Сравнить геометрию и разрешённые ссылки без ID отображения.
    model.clipSamePath = function(a, b) {
        var link = true;
        if (!!a[7] + !!b[7]) {
            link = !(a[7] - b[7]);
        }
        var action = 1;
        if (!!a[8] + !!b[8]) {
            action = !!a[8] * !!b[8] * !(a[8] - b[8]);
        }
        if (!!a[10] + !!b[10]) {
            action = action * !!a[10] * !!b[10] * !(a[10] - b[10]);
        }
        return link * action * !(a[0] - b[0]) * !(a[1] - b[1]) * !(a[2] - b[2]) *
            same(a[4], b[4]) * same("" + a[6], "" + b[6]) *
            same("" + a[9], "" + b[9]) * same(encode(a[3]), encode(b[3]));
    };

    // EN: Compare every authored track and key before reusing a matching definition.
    // RU: Сравнить слои и ключи перед повторным использованием определения.
    var equalTimeline = function(left, right, pathEqual) {
        var matched = !(left[0].length - right[0].length) * !(left[3] - right[3]) *
            same(left[1].join(","), right[1].join(",")) * same(left[2].join(","), right[2].join(","));
        var layer = 0;
        while (matched * Math.max(0, left[0].length - layer)) {
            var a = left[0][layer];
            var b = right[0][layer];
            matched = same(a[0], b[0]) * !(a[1] - b[1]) * !(!!a[3] - !!b[3]) * equalKeys(a[2], b[2], pathEqual);
            layer = layer + 1;
        }
        return matched;
    };

    // EN: Compare linkage, source, registration and optional independent timelines.
    // RU: Сравнить ID, код, регистрацию и необязательные независимые таймлайны.
    model.sameClipEntry = function(a, b, pathEqual) {
        var left = a[4];
        var right = b[4];
        var matched = !left * !right;
        if (!!left * !!right) {
            matched = same(left[1], right[1]) * same(left[2], right[2]) *
                same("" + left[3], "" + right[3]) * same("" + left[4], "" + right[4]) *
                !(a[3][2] - b[3][2]) * !(a[3][3] - b[3][3]) * !(!!a[5] - !!b[5]);
            if (matched * !!a[5]) {
                matched = equalTimeline(a[5], b[5], pathEqual);
            }
        }
        return matched;
    };

    // EN: Give each copied shape a new render identity in the destination.
    // RU: Выдать каждой копии фигуры новый ID отображения в получателе.
    var copyShapes = function(shapes, copyPath) {
        var result = [];
        var at = 0;
        while (Math.max(0, shapes.length - at)) {
            var kept = result.push(copyPath(shapes[at]));
            at = at + 1;
        }
        var tagged = model.identify(result);
        return result;
    };

    // EN: Remap referenced slots in all keys, including hidden and inactive layers.
    // RU: Перенести номера ссылок во всех ключах, в том числе скрытых и неактивных.
    model.copyClipArtwork = function(asset, library, copyPath) {
        var result = asset.slice();
        if (asset[5]) {
            var scope = model.assetScene(asset, library, 12);
            var layers = [];
            var at = 0;
            while (Math.max(0, scope[0].length - at)) {
                var layer = scope[0][at];
                var keys = [];
                var item = 0;
                while (Math.max(0, layer[2].length - item)) {
                    var key = layer[2][item];
                    var kept = keys.push([key[0], copyShapes(key[1], copyPath), key[2]]);
                    item = item + 1;
                }
                var kept = layers.push([layer[0], layer[1], keys, layer[3]]);
                at = at + 1;
            }
            scope[0] = layers;
            result = model.withClipTimeline(asset, scope);
        } else {
            result[2] = copyShapes(asset[2], copyPath);
        }
        return result;
    };

    // EN: Allocate a fresh serial for a copied clip, retaining an unused linkage.
    // RU: Выдать копии новый номер, сохранив свободный ID экспорта.
    model.copyClipInfo = function(library, source) {
        var info = model.newClipInfo(library);
        if (!model.clipLinkIndex(library, source[1])) {
            info[1] = source[1];
        }
        info[2] = source[2];
        info[3] = source[3];
        info[4] = source[4];
        return info;
    };
};
