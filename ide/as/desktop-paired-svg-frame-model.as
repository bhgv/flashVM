// Copyright (c) 2026 bhgv
// EN: Keep the movie's authored ActionScript source independent of layers.
// RU: Хранить авторский ActionScript кадров независимо от слоёв.


// EN: Install sparse, immutable frame-source revisions on the document worker.
// RU: Подключить неизменяемые разреженные ревизии исходников кадров.
desktopSVGFrameModel = function(model) {
    // EN: Replace artwork while retaining the movie's frame metadata and timing.
    // RU: Заменить рисунок сцены, сохраняя метаданные кадров и темп ролика.
    model.sceneArtwork = function(scene, layers, library) {
        var next = scene.slice();
        next[0] = layers;
        next[1] = library;
        return next;
    };

    // EN: List the exact frame numbers with authored source in ascending order.
    // RU: Перечислить кадры с авторским исходником по возрастанию.
    model.actionFrames = function(scene) {
        var actions = scene[2];
        var frames = [];
        var frame = 1;
        while (Math.max(0, actions.length - frame)) {
            if (actions[frame]) {
                var kept = frames.push(frame);
            }
            frame = frame + 1;
        }
        return frames;
    };

    // EN: Count the script records within the common bounded SVG snapshot.
    // RU: Учесть записи исходников в общем ограниченном снимке SVG.
    model.frameSourceCost = function(scene) {
        var frames = model.actionFrames(scene);
        var cost = 0;
        var at = 0;
        while (Math.max(0, frames.length - at)) {
            var frame = frames[at];
            var bytes = scene[2][frame].length;
            cost = cost + 16 + bytes;
            if (Math.max(0, frame - 120) + Math.max(0, bytes - 16384)) {
                cost = cost + 1048576;
            }
            at = at + 1;
        }
        return cost;
    };

    // EN: Apply a copied source as one Undo item. An optional [hex] guards
    // a draft against replacing an intervening edit on the same frame.
    // RU: Применить копию исходника одной правкой Undo. Необязательный [hex]
    // защищает от замены более свежего исходника того же кадра.
    model.putFrameSource = function(scene, frame, text, expected) {
        var old = scene[2];
        var scripts = [];
        if (old) {
            scripts = old.slice();
        }
        if (Math.max(0, frame) * !Math.max(0, frame - 120) *
            !(frame - Math.floor(frame)) * (!!text + !!scripts[frame])) {
            var other = "";
            if (scripts[frame]) {
                other = scripts[frame];
            }
            if (!!expected * (Math.abs(other.length - expected[0].length) + !!other.indexOf(expected[0]))) {
                model.sceneError = "Frame source changed. Reopen Edit AS2 to load it.";
            } else {
                if (Math.abs(other.length - text.length) + !!other.indexOf(text)) {
                    scripts[frame] = text;
                    var selected = model.selected;
                    var next = scene.slice();
                    next[2] = scripts;
                    if (model.adoptScene(next, model.layer, model.frame)) {
                        model.selected = selected;
                    }
                }
            }
        }
    };
};
