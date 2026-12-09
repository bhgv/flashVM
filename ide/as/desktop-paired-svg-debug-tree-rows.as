// Copyright (c) 2026 bhgv
// EN: Project the live MovieClip tree for the debugger sidebar.
// RU: Строить видимое дерево MovieClip для полки отладчика.


// EN: Project the parent-first snapshot onto visible parents. Hidden graphics
// pass their projected parent through even if they were folded in full view.
// RU: Пересчитать родителей в снимке. Скрытая графика передаёт своего
// видимого родителя дочерним клипам, даже если раньше была свёрнута.
desktopMovieClipRows = function(tree) {
    var rows = [];
    var parents = [];
    var children = [];
    parents["clip:0"] = [0, 0, false];
    var at = 0;
    while (at < tree.rows.length) {
        var row = tree.rows[at];
        var key = "clip:" + row[0];
        var parent = parents["clip:" + row[1]];
        var symbol = row.projectSymbol;
        var hidden = !tree.showGraphics && symbol && symbol[0] == "Graphics";
        if (row[0] == tree.focus) {
            parent = parents["clip:0"];
        }
        if (parent && (!tree.focus || row[0] == tree.focus || row[1] != 0)) {
            if (hidden) {
                parents[key] = parent;
            } else {
                children["clip:" + parent[0]] = true;
                if (!parent[2]) {
                    var added = rows.push([row, parent[1]]);
                }
                var folded = row[0] != tree.focus && tree.closed[key];
                parents[key] = [row[0], parent[1] + 1, parent[2] || folded];
            }
        }
        at = at + 1;
    }
    tree.children = children;
    return rows;
};
