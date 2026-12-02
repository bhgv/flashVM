// Copyright (c) 2026 bhgv
// EN: Dispatch ordered editing commands and freeze snapshots only for file I/O.
// RU: Выполнять команды по порядку и фиксировать снимки лишь для файлового обмена.


// EN: Return the ordered reducer and snapshot reader for this document.
// RU: Вернуть обработчик очереди и чтение снимка данного документа.
desktopSVGCommands = function(model, codec, tools, gesture, ink, plan, finish) {
    var read = codec[1];
    var serialize = codec[2];
    var view = plan[0];
    var path = plan[1];
    return function(job) {
        var op = job[1];
        var sequence = job[0];
        var result = false;
        if (!op.indexOf("load")) {
            model.loading = model.loading + job[2];
            if (job[3]) {
                model.shapes = read(model.loading);
                model.loading = "";
                model.frozenChange = 0 - 1;
                var tagged = model.identify(model.shapes);
                model.ready = true;
            } else {
                result = [sequence, "loading"];
            }
        } else {
            if (!op.indexOf("part")) {
                var end = Math.min(model.frozen.length, job[2] + 2048);
                result = [sequence, "part", model.frozen.substring(job[2], end), end];
            } else {
                if (!op.indexOf("path")) {
                    result = path(sequence, job[2], job[3]);
                } else {
                    if (!op.indexOf("freeze")) {
                        finish();
                        if (model.change - model.frozenChange) {
                            model.frozen = serialize(model.shapes);
                            model.frozenChange = model.change;
                        }
                        result = [sequence, "frozen", model.frozen.length, 0, 0, model.change];
                    }
                }
            }
            if (!op.indexOf("cancel")) {
                model.origin = false;
                model.edit = false;
                model.draft = false;
                model.movingNode = false;
            }
            if (!op.indexOf("ink")) {
                var added = ink(job);
            }
            if (!op.indexOf("tool")) {
                tools(job[2], [job[3], job[4]]);
            }
            if (!op.indexOf("point")) {
                gesture(job);
            }
            if (!op.indexOf("name")) {
                var error = model.nameObject(job[2], job[3]);
                if (error) {
                    result = [sequence, "nameRefused", error];
                }
            }
            if (!op.indexOf("copy")) {
                var shapes = [];
                if (model.selected + 1) {
                    var found = shapes.push(model.shapes[model.selected]);
                    if (job[2]) {
                        tools(25, []);
                    }
                }
                var copied = serialize(shapes);
                result = [sequence, "copy", copied.substr(0, 60000)];
            }
            if (!op.indexOf("paste") * !!job[2]) {
                var shapes = read(job[2]);
                if (shapes.length) {
                    var at = model.shapes.length;
                    if (model.selected + 1) {
                        at = model.selected;
                    }
                    var shape = shapes[0];
                    if (model.hasObjectId(shape[6], model.selected)) {
                        shape[6] = "";
                    }
                    var list = model.shapes.slice();
                    var inserted = list.splice(at, !!(model.selected + 1), shape);
                    var committed = model.commit(list);
                }
            }
        }
        if (!result) {
            result = view(sequence);
        }
        return result;
    };
};
