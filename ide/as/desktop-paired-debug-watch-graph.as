// Copyright (c) 2026 bhgv
// EN: Lay out selectable neighbors of one identity in a copied debugger graph.
// RU: Расположить соседние узлы выбранного объекта в копии графа отладчика.


// EN: Connect two nodes left to right with a head at the destination row.
// RU: Соединить узлы слева направо со стрелкой у строки получателя.
desktopWatchArrow = function(clip, left, right, fromY, toY) {
    var theme = clip.lineStyle(1, 4941090, 100);
    var joint = right - 6;
    var moved = clip.moveTo(left, fromY);
    var drawn = clip.lineTo(joint, toY);
    var drawn = clip.lineTo(right, toY);
    var drawn = clip.lineTo(joint, toY - 4);
    var moved = clip.moveTo(right, toY);
    var drawn = clip.lineTo(joint, toY + 4);
};


// EN: Format one stop-local object or frame identity as the label of a node.
// RU: Оформить номер объекта или кадра текущей остановки для подписи узла.
desktopWatchNodeName = function(id) {
    var label = "Object #" + id.substr(1);
    if (!id.indexOf("f")) {
        label = "Frame " + id.substr(1);
    }
    return label;
};


// EN: Collect up to three distinct neighboring identities for one side of the graph.
// RU: Собрать до трёх различных соседних номеров для одной стороны графа.
desktopWatchNeighbors = function(rows, column) {
    var nodes = [];
    var used = [];
    var at = 0;
    while (Math.max(0, rows.length - at) * Math.max(0, 3 - nodes.length)) {
        var id = rows[at][column];
        if (_root.desktopWatchIdentity(id) * !used[id]) {
            used[id] = true;
            var inserted = nodes.push(id);
        }
        at = at + 1;
    }
    return nodes;
};


// EN: Draw up to three nodes and expose their hit depths. The edge list retains every field.
// RU: Нарисовать до трёх узлов и сохранить области щелчков. В списке связей остаются все поля.
desktopWatchGraphSide = function(graph, watch, nodes, column, x, node) {
    var incoming = !column;
    var at = 0;
    while (Math.max(0, nodes.length - at)) {
        var depth = 1 + column * 4 + at;
        var y = 16 + at * 20;
        var shown = _root.paintDesktopSVGSceneButton(graph.nodes, depth, _root.desktopWatchNodeName(nodes[at]),
            [x, y, node - 20, 18], false);
        watch.graphNodes[depth] = nodes[at];
        var from = x + node - 20;
        var to = x;
        if (incoming) {
            var arrow = _root.desktopWatchArrow(graph, from, node + 5, y + 9, 44);
        } else {
            var arrow = _root.desktopWatchArrow(graph, 2 * node - 5, to, 44, y + 9);
        }
        at = at + 1;
    }
};


// EN: Paint the selected identity between its incoming and outgoing neighbors.
// RU: Показать выбранный узел между входящими и исходящими соседями.
desktopWatchGraph = function(canvas, watch, width, top) {
    var graph = canvas.createEmptyMovieClip("graph", 5);
    graph._y = top;
    var hits = graph.createEmptyMovieClip("nodes", 4);
    watch.graphNodes = [];
    var node = Math.floor(width / 3);
    var box = _root.paintDesktopSVGRect(graph, node + 5, 33, node - 10, 22, 13290196);
    var left = _root.desktopCodeText(graph, "incoming", 1, 4, 0, node - 15, 17, 2110501);
    left.text = "Incoming";
    var focus = _root.desktopCodeText(graph, "identity", 2, node + 9, 35, node - 16, 17, 2110501);
    focus.text = _root.desktopWatchNodeName(watch.focus);
    var right = _root.desktopCodeText(graph, "outgoing", 3, 2 * node + 14, 0, node - 15, 17, 2110501);
    right.text = "Outgoing";
    var predecessors = _root.desktopWatchNeighbors(watch.incoming[watch.focus], 0);
    var successors = _root.desktopWatchNeighbors(watch.parents[watch.focus], 1);
    var drawn = _root.desktopWatchGraphSide(graph, watch, predecessors, 0, 4, node);
    var drawn = _root.desktopWatchGraphSide(graph, watch, successors, 1, 2 * node + 16, node);
};


// EN: Center the graph on a clicked neighbor and reveal its first copied edge.
// RU: Поставить выбранного соседа в центр и показать его первую связь.
clickDesktopWatchGraph = function(watch, canvas, x, y) {
    var depth = canvas.graph.nodes.getChildDepthAtPoint(x, y);
    var id = watch.graphNodes[depth];
    if (!!depth * !!id) {
        watch.focus = id;
        watch.top = 0;
    }
    return !!depth * !!id;
};
