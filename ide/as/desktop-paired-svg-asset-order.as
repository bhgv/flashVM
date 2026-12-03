// Copyright (c) 2026 bhgv
// EN: Traverse a scene library graph once in dependency order.
// RU: Обходить граф библиотеки с учётом зависимостей без повторов.


// EN: Return one-based slots with all dependencies before their groups.
// If root is zero visit the whole library. A missing dependency or cycle fails.
// RU: Вернуть номера записей, где зависимости идут перед группами. Нулевой
// root означает всю библиотеку. Недостающая ссылка или цикл дают отказ.
desktopSVGAssetOrder = function(library, root, exposures) {
    var states = [];
    var ordered = [];
    var good = true;

    // EN: Mark a slot on entry and finish it after all containing references.
    // RU: Пометить запись при входе и завершить после обхода её ссылок.
    var visit = function(slot) {
        var asset = library[slot - 1];
        var state = states[slot];
        if (!asset + !!state * !(state - 1)) {
            good = false;
        } else {
            if (!state) {
                states[slot] = 1;
                var lists = exposures(asset);
                var list = 0;
                while (good * Math.max(0, lists.length - list)) {
                    var shapes = lists[list];
                    var at = 0;
                    while (good * Math.max(0, shapes.length - at)) {
                        var child = shapes[at][7];
                        if (child) {
                            var visited = visit(child);
                        }
                        at = at + 1;
                    }
                    list = list + 1;
                }
                states[slot] = 2;
                var kept = ordered.push(slot);
            }
        }
    };

    if (root) {
        var visited = visit(root);
    } else {
        var at = 0;
        while (good * Math.max(0, library.length - at)) {
            if (library[at]) {
                var visited = visit(at + 1);
            }
            at = at + 1;
        }
    }
    var result = false;
    if (good) {
        result = ordered;
    }
    return result;
};
