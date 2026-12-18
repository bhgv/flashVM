// Copyright (c) 2026 bhgv
// EN: Dispatch ordered editing commands and freeze snapshots only for file I/O.
// RU: Выполнять команды по порядку и фиксировать снимки лишь для файлового обмена.


// EN: Return the ordered reducer and snapshot reader for this document.
// RU: Вернуть обработчик очереди и чтение снимка данного документа.
desktopSVGCommands = function(model, codec, tools, gesture, ink, plan, finish) {
    var read = codec[1];
    var serialize = codec[2];
    var readScene = model.sceneFile[0];
    var writeScene = model.sceneFile[1];
    var view = plan[0];
    var path = plan[1];
    var onion = plan[2];


    // EN: Finish pending artwork and freeze one revision for sequence. A movie
    // reply carries copied SVG bytes and the same revision's FPS for the guest.
    // RU: Завершить рисунок и зафиксировать одну ревизию для sequence. Ответ
    // ролика содержит копию SVG и частоту той же ревизии для проигрывателя.
    var freeze = function(sequence, movie, slot) {
        finish();
        if (model.change - model.frozenChange) {
            if (model.scene) {
                model.frozen = writeScene(model.scene);
            } else {
                model.frozen = serialize(model.shapes, false);
            }
            model.frozenChange = model.change;
        }
        var result = [sequence, "frozen", model.frozen.length, 0, 0, model.change];
        if (movie) {
            var timing = model.movieTiming(model.sceneValue());
            var pivot = false;
            var shape = model.shapes[model.selected];
            if (!!slot * !(shape[7] - slot)) {
                pivot = model.registration(shape, model.rootScene()[1])[0];
            }
            result = [sequence, "movie", model.frozen, timing[0], pivot, model.change];
        }
        return result;
    };


    // EN: Execute one ordered worker job and return its copied reply.
    // RU: Выполнить одну команду потока по порядку и вернуть копию ответа.
    return function(job) {
        var op = job[1];
        var sequence = job[0];
        var result = false;
        model.sceneError = "";
        if (op == "readDebugSource" || op == "putDebugSource") {
            if (op == "putDebugSource") {
                var completed = finish();
            }
            var edited = model.editDebugSource(job);
            if (edited) {
                result = edited;
            }
        }
        if (!op.indexOf("clip") + !op.indexOf("putFrameSource") + !op.indexOf("readFrameSource")) {
            result = model.sourceAndClipCommand(job, view, finish);
        }
        if (!op.indexOf("load")) {
            model.loading = model.loading + job[2];
            if (job[3]) {
                var scene = readScene(model.loading);
                if (scene) {
                    model.scene = scene;
                    model.symbolSlot = 0;
                    model.symbolParents = [];
                    var sought = model.seek(scene, 0, 1);
                } else {
                    model.shapes = read(model.loading);
                }
                model.loading = "";
                model.frozenChange = 0 - 1;
                var tagged = model.identify(model.shapes);
                model.ready = true;
            } else {
                result = [sequence, "loading"];
            }
        }
        if (!op.indexOf("part")) {
            var end = Math.min(model.frozen.length, job[2] + 2048);
            result = [sequence, "part", model.frozen.substring(job[2], end), end];
        }
        if (!op.indexOf("path")) {
            var part = 0;
            if (job[4]) {
                part = job[4];
            }
            result = path(sequence, job[2], job[3], part, job[5]);
        }
        var movie = !op.indexOf("movieSnapshot");
        if (!op.indexOf("freeze") + movie) {
            result = freeze(sequence, movie, job[2]);
        }
        if (!op.indexOf("onion")) {
            result = onion(sequence, job[2], job[3], job[4]);
        }
        if (!op.indexOf("cancel")) {
            model.origin = false;
            model.edit = false;
            model.marquee = false;
            model.draft = false;
            model.movingNode = false;
            model.pivotMode = false;
            model.pivotDraft = false;
            model.cancelPath();
        }
        if (!op.indexOf("ink")) {
            var added = ink(job);
        }
        if (!op.indexOf("tool")) {
            tools(job[2], [job[3], job[4]]);
        }
        if (!op.indexOf("camera")) {
            var vertical = job[2];
            var camera = model.camera;
            var extent = 9000 - 3600 * vertical;
            var visible = Math.min(extent, job[4]);
            var center = Math.round(0 - 4000 + 1600 * vertical + visible / 2 +
                (extent - visible) * Math.max(0, Math.min(1, job[3])));
            model.camera = [camera[0], camera[1] * vertical + center * !vertical,
                camera[2] * !vertical + center * vertical];
            result = [sequence, "camera", model.camera];
        }
        if (!op.indexOf("panCamera")) {
            var camera = model.camera;
            model.camera = [camera[0], Math.round(Math.max(0 - 4000, Math.min(5000, job[2]))),
                Math.round(Math.max(0 - 2400, Math.min(3000, job[3])))];
            result = [sequence, "camera", model.camera];
        }
        if (!op.indexOf("ruler")) {
            result = model.rulerCommand(job);
        }
        if (!op.indexOf("point")) {
            if (job[7] * job[8]) {
                model.viewWide = job[7];
                model.viewHigh = job[8];
            }
            gesture(model.snapGesture(job));
            if (model.transformPreview) {
                result = [sequence, "objectDrag", model.transformPreview];
            }
        }
        if (!op.indexOf("scene")) {
            model.sceneCommand(job);
        }
        if (!op.indexOf("name") + !op.indexOf("frameLabel") + !op.indexOf("movieTiming") +
            !op.indexOf("objectStyle") + !op.indexOf("objectGeometry")) {
            var error = model.fieldCommand(op, job[2], job[3]);
            if (error) {
                result = [sequence, "nameRefused", error];
            }
        }
        if (!op.indexOf("copy")) {
            var copied = model.copyObject();
            if (!!copied * job[2]) {
                tools(25, []);
            }
            result = [sequence, "copy", copied];
        }
        if (!op.indexOf("paste") * !!job[2]) {
            var pasted = model.pasteObject(job[2]);
        }
        if (!result) {
            result = view(sequence);
        }
        return result;
    };
};
