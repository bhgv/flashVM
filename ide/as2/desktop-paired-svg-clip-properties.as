// Copyright (c) 2026 bhgv
// EN: Admit checked clip source and library names in document order.
// RU: Принимать проверенный код клипов и имена библиотеки в порядке правок.


// EN: Install immutable property changes for the borrowed worker model.
// RU: Подключить неизменяемые правки свойств к модели потока.
desktopSVGClipProperties = function(model) {
    // EN: Dispatch source and clip requests, with an explicit reply for reads and grouping.
    // RU: Обработать запросы кода и клипов с отдельным ответом для чтения и группировки.
    model.sourceAndClipCommand = function(job, view, finish) {
        var op = job[1];
        var result = false;
        if (!op.indexOf("clipContext")) {
            var selected = model.contextSelection(job[2], job[3], job[4]);
        }
        if (!op.indexOf("clipGroup")) {
            var completed = finish();
            var slot = model.groupMovieClip(model.sceneValue());
            result = [job[0], "clipGroup", slot, view(job[0])];
        }
        if (!op.indexOf("clipSourceRead")) {
            var entry = model.sceneValue()[1][job[2] - 1];
            result = [job[0], "clipSourceRead", entry[4]];
        }
        if (!op.indexOf("clipDeletePlan")) {
            result = [job[0], "clipDeletePlan", model.clipDeletePlan(job[2])];
        }
        if (!(op.length - 10) * !op.indexOf("clipDelete")) {
            var completed = finish();
            var removed = model.removeMovieClip(job[2], job[3], job[4]);
        }
        if (!op.indexOf("clipProperty")) {
            var completed = finish();
            var changed = model.putClipProperty(model.sceneValue(), job[2], job[3], job[4], job[5]);
        }
        if (!op.indexOf("putFrameSource")) {
            var completed = finish();
            var applied = model.putFrameSource(model.sceneValue(), job[2], job[3], job[4]);
        }
        if (!op.indexOf("readFrameSource")) {
            var scripts = model.sceneValue()[2];
            result = [job[0], "frameSource", scripts[job[2]]];
        }
        return result;
    };

    // EN: Compare copied metadata strings exactly, including empty source.
    // RU: Сравнить метаданные точно, включая пустой исходник.
    var same = function(left, right) {
        return !(left.length - right.length) * !left.indexOf(right);
    };


    // EN: Update a display name, export ID or source. guard holds the serial
    // and old field value, so a delayed draft cannot replace newer content.
    // RU: Изменить имя, ID экспорта или код. guard хранит серийный номер и
    // старое значение поля, чтобы задержанный черновик не затёр новый код.
    model.putClipProperty = function(scene, slot, field, value, guard) {
        var library = scene[1];
        var asset = library[slot - 1];
        var allowed = false;
        if (asset) {
            var info = asset[4];
            var serial = 0;
            if (info) {
                serial = info[0];
            }
            var old = asset[0];
            if (field) {
                old = info[field];
                if (field >= 2 && !old) {
                    old = "";
                }
            }
            if (!(serial - guard[0]) * same(old, guard[1]) * (!field + !!info)) {
                var occupied = 0;
                if (!field) {
                    occupied = model.symbolIndex(library, value);
                }
                if (!(field - 1)) {
                    occupied = model.clipLinkIndex(library, value);
                }
                var valid = !(!!occupied * (occupied - slot));
                if (field < 2) {
                    valid = valid * !!value.length * model.validObjectId(value);
                } else {
                    valid = valid && field <= 4 && value.length <= 16384;
                }
                if (valid) {
                    allowed = true;
                    if (!same(old, value)) {
                        var updated = asset.slice();
                        if (!field) {
                            updated[0] = value;
                        } else {
                            var properties = info.slice();
                            properties[field] = value;
                            updated[4] = properties;
                            if (!(field - 2) * !!updated[5]) {
                                var timeline = updated[5].slice();
                                timeline[1] = timeline[1].slice();
                                timeline[1][1] = value;
                                updated[5] = timeline;
                            }
                        }
                        var next = library.slice();
                        next[slot - 1] = updated;
                        var selection = model.picked();
                        var root = model.rootScene();
                        allowed = model.adoptDocument(model.sceneArtwork(root, root[0], next));
                        if (allowed) {
                            model.select(selection);
                        }
                    }
                } else {
                    model.sceneError = "Use an unused, valid library name or linkage ID.";
                }
            }
        }
        if (!allowed * !model.sceneError) {
            model.sceneError = "The library entry changed. Reopen its editor.";
        }
        return allowed;
    };
};
