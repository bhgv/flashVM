// Copyright (c) 2026 bhgv
// EN: Compile definition-bound ActionScript for all authored sprite frames.
// RU: Компилировать ActionScript определений для всех авторских кадров спрайтов.


// EN: Return [diagnostic, blocks indexed by slot then frame] from the frame compiler.
// RU: Вернуть [диагностика, блоки по номерам определений и кадров] компилятора.
desktopSVGClipActions = function(model, scene, compile, decode, files, strings) {
    var actions = [];
    var failure = "";
    var library = scene[1];
    var at = 0;
    while (!failure * Math.max(0, library.length - at)) {
        var entry = library[at];
        if (entry[4]) {
            var scope = model.assetScene(entry, library, 12);
            var frames = model.actionFrames(scope);
            var blocks = [];
            var index = 0;
            while (!failure * Math.max(0, frames.length - index)) {
                var frame = frames[index];
                var result = compile(files, strings, decode(scope[2][frame]));
                if (result[0]) {
                    blocks[frame] = result[0];
                } else {
                    failure = entry[0] + " frame " + frame + " " + result[1];
                }
                index = index + 1;
            }
            actions[at + 1] = blocks;
        }
        at = at + 1;
    }
    return [failure, actions];
};
