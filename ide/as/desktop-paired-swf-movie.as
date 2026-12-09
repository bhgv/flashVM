// Copyright (c) 2026 bhgv
// EN: Plan a movie from the same exposure sampler as the IDE.
// RU: Составлять план ролика из той же выборки кадров, что и в IDE.


// EN: Return the ordered logical scene plan for the Dis linker. No bit packing
// takes place here. Focus is a clip slot and registration or zero for the root.
// debugClips collects character IDs and project names for this exact build.
// RU: Вернуть логический план сцены для линкера Dis. focus содержит номер
// клипа и точку регистрации либо ноль для корневой сцены. debugClips собирает
// номера ресурсов и имена проекта именно этой сборки.
desktopSWFMovie = function(model, scene, tools, actions, focus, encodePath, debugClips) {
    var makeShape = tools[0];
    var makeRecords = tools[1];
    var makeDictionary = tools[2];
    var writeTimeline = tools[5];
    var changes = tools[11];
    var shape = makeShape(encodePath);
    var records = makeRecords();
    var output = scene;
    var fps = model.movieTiming(scene)[0];
    var slot = focus[0];
    var selected = slot && scene[1][slot - 1][4];
    if (selected) {
        output = model.assetScene(scene[1][slot - 1], scene[1], fps);
    }
    var frames = model.movieExtent(output);
    var chunks = ["SWLP1 " + fps + " " + frames];
    var size = chunks[0].length;
    var allowed = true;

    // EN: Keep the plan within the resident's checked input byte budget.
    // RU: Уложить план в проверенный бюджет входных байтов сервиса.
    var emit = function(record) {
        if (allowed) {
            size = size + record.length + 1;
            allowed = !Math.max(0, size - 33554432);
            if (allowed) {
                var added = chunks.push(record);
            }
        }
    };

    var dictionaryTools = [shape, tools[3], records, tools[4], actions.clips, writeTimeline, tools[6], tools[10]];
    dictionaryTools[8] = changes;
    dictionaryTools[9] = debugClips;
    var dictionary = makeDictionary(model, scene, dictionaryTools, emit);
    var place = dictionary[0];
    var failed = dictionary[1];
    var exports = dictionary[2];
    var linked = exports();
    var good = function() {
        return allowed && !failed();
    };
    var put = records[0];
    if (selected) {
        var show = dictionary[3];
        var child = show(slot, focus[1]);
        var written = emit(put(child[0], 1, child[1], "testClip"));
        var at = 0;
        while (Math.max(0, frames - at)) {
            var written = emit("F");
            at = at + 1;
        }
        var written = emit("E");
    } else {
        // EN: The root timeline records stage coordinates directly.
        // RU: Корневой таймлайн записывает координаты сцены напрямую.
        var placeOnStage = function(id, depth, transform, name) {
            var written = emit(put(id, depth, transform, name));
        };
        var written = writeTimeline(model, output, frames, actions, place, [placeOnStage, emit], good, changes);
    }
    var plan = false;
    if (good()) {
        plan = chunks.join("\n");
    }
    return plan;
};
