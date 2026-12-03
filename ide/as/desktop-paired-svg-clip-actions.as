// Copyright (c) 2026 bhgv
// EN: Compile definition-bound ActionScript for SWF sprite frames.
// RU: Компилировать код определений для кадров спрайтов SWF.


// EN: Return [diagnostic, blocks indexed by slot] using the frame compiler.
// RU: Вернуть [диагностика, блоки по номерам записей] через компилятор кадров.
desktopSVGClipActions = function(library, compile, decode, files, strings) {
    var actions = [];
    var failure = "";
    var at = 0;
    while (!failure * Math.max(0, library.length - at)) {
        var entry = library[at];
        var info = entry[4];
        if (info[2]) {
            var result = compile(files, strings, decode(info[2]));
            if (result[0]) {
                actions[at + 1] = result[0];
            } else {
                failure = entry[0] + " " + result[1];
            }
        }
        at = at + 1;
    }
    return [failure, actions];
};
