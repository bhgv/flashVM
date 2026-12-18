// Copyright (c) 2026 bhgv
// EN: Edit the exact Stage or MovieClip unit without moving the graphics playhead.
// RU: Править точную единицу Stage или MovieClip без смены позиции редактора сцены.


// EN: Install read and apply commands on the private SVG worker model.
// RU: Установить команды чтения и записи на частной модели SVG.
desktopSVGDebugEditModel = function(model) {
    // EN: Decode the SWD unit and borrow the corresponding timeline and frame source.
    // RU: Разобрать единицу SWD и получить нужный таймлайн и исходник кадра.
    var resolve = function(unit) {
        var slot = unit >>> 7;
        var frame = unit & 127;
        var root = model.rootScene();
        var scope = root;
        var asset = false;
        if (slot) {
            asset = root[1][slot - 1];
            scope = false;
            if (asset && asset[1] == "g") {
                scope = model.assetScene(asset, root[1], model.movieTiming(root)[0]);
            }
        }
        var result = false;
        if (scope && frame >= 1 && frame <= 120) {
            result = [root, scope, slot, frame, asset, scope[2][frame] || ""];
        }
        return result;
    };


    // EN: Read or replace the guarded source atomically as one document Undo item.
    // RU: Прочитать или заменить проверенный исходник одной операцией Undo документа.
    model.editDebugSource = function(job) {
        var current = resolve(job[2]);
        var result = false;
        if (job[1] == "readDebugSource") {
            result = [job[0], "debugSource", current[5], !!current, current[4][4][0] | 0];
        } else {
            if (!current || current[5] != job[4] || (current[4][4][0] | 0) != job[5]) {
                model.sceneError = "Source changed. Cancel and reopen this editor.";
            } else {
                if (current[5] != job[3]) {
                    var scope = current[1].slice();
                    var scripts = scope[2].slice();
                    scripts[current[3]] = job[3];
                    scope[2] = scripts;
                    var root = scope;
                    if (current[2]) {
                        var document = current[0];
                        var library = document[1].slice();
                        library[current[2] - 1] = model.withClipTimeline(current[4], scope);
                        root = model.sceneArtwork(document, document[0], library);
                    }
                    var selected = model.selected;
                    if (model.adoptDocument(root)) {
                        model.selected = selected;
                    }
                }
            }
        }
        return result;
    };
};
