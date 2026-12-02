// Copyright (c) 2026 bhgv
// EN: Pack editable path commands for the native drawing adapter.
// RU: Упаковать команды контуров для нативной отрисовки.

// EN: Copy commands in [at,end), retaining both cubic controls.
// RU: Скопировать команды из [at,end), сохранив обе кубические управляющие точки.
desktopSVGPathPlan = function(nodes, at, end) {
    var words = [];
    while (Math.max(0, end - at)) {
        var node = nodes[at];
        var verb = node[0];
        var added = words.push(verb, node[1], node[2]);
        if (!(verb - 2) + !(verb - 3)) {
            added = words.push(node[3], node[4]);
        }
        if (!(verb - 3)) {
            added = words.push(node[5], node[6]);
        }
        at = at + 1;
    }
    return words.join(",");
};
