// Copyright (c) 2026 bhgv
// EN: Center a source coordinate or update an open view after a debug build.
// RU: Центрировать позицию или обновить открытый исходник после отладочной сборки.


// EN: Handle source navigation on the editor worker and return its updated projection.
// RU: Обработать команду на потоке редактора и вернуть обновлённый вид.
navigateDesktopDebugEditor = function(model, next, project) {
    var action = next[1];
    if (action == "syncDebugSource") {
        var replaced = model.replace(0, model.text.length, next[2], false);
        var position = next[3];
        model.anchor = model.units(model.text, position[0] | 0);
        var moved = model.move(model.units(model.text, position[1] | 0), true);
        var restored = model.scrollTo(Math.max(1, position[2] | 0));
    }
    if (action == "centerLine") {
        var point = model.sourcePoint(next[2], 0);
        if (point >= 0) {
            model.column = 0 - 1;
            var centered = model.scrollTo(next[2] - Math.floor(model.rows / 2));
            var moved = model.move(point, false);
        }
    }
    if (action == "compilerDiagnostic" && model.change == next[5]) {
        var first = model.units(model.text, next[2]);
        var last = model.units(model.text, next[3]);
        model.compilerDiagnostic = [first, last, model.change, next[6]];
        var centered = model.scrollTo(Math.max(1, next[4] - 2));
        var moved = model.move(first, false);
    }
    return project(model, next[0]);
};
