// Copyright (c) 2026 bhgv
// EN: Project and store symbol timelines without duplicating the shared library.
// RU: Открывать и сохранять таймлайны символов с общей библиотекой.


// EN: Install scope conversion on the private document or export model.
// RU: Подключить преобразование областей к модели документа или экспорта.
desktopSVGClipTimeline = function(model) {
    // EN: Borrow layers, scripts and labels with the containing movie's frame rate.
    // RU: Получить слои, код и метки с частотой кадров содержащего ролика.
    model.assetScene = function(entry, library, fps) {
        var timeline = entry[5];
        var shapes = entry[2];
        var result = [];
        if (timeline) {
            result = [timeline[0], library, timeline[1], timeline[2], [fps, timeline[3]]];
        } else {
            if (!entry[1].indexOf("v")) {
                shapes = [entry[2]];
            }
            var source = [];
            if (entry[4][2]) {
                source[1] = entry[4][2];
            }
            result = [[["Layer_1", true, [[1, shapes]]]], library, source, [], [fps, 0]];
        }
        return result;
    };

    // EN: Freeze edited layers and keep the first exposure ready for SVG rendering.
    // RU: Сохранить правки слоёв и подготовить первый кадр для показа SVG.
    model.withClipTimeline = function(entry, scope) {
        var result = entry.slice();
        var first = model.scenePaths(scope, 1);
        var identified = model.identify(first);
        var info = entry[4].slice();
        info[2] = "";
        if (scope[2][1]) {
            info[2] = scope[2][1];
        }
        result[2] = first;
        result[4] = info;
        result[5] = [scope[0], scope[2], scope[3], scope[4][1]];
        return result;
    };
};


// EN: Return the authored shape lists of a library group for dependency scans.
// RU: Получить списки фигур всех авторских ключей для обхода зависимостей.
desktopSVGAssetFrames = function(asset) {
    var lists = [];
    if (!!asset * !asset[1].indexOf("g")) {
        lists = [asset[2]];
        var timeline = asset[5];
        if (timeline) {
            lists = [];
            var layer = 0;
            while (Math.max(0, timeline[0].length - layer)) {
                var keys = timeline[0][layer][2];
                var at = 0;
                while (Math.max(0, keys.length - at)) {
                    var kept = lists.push(keys[at][1]);
                    at = at + 1;
                }
                layer = layer + 1;
            }
        }
    }
    return lists;
};
