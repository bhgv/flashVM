// Copyright (c) 2026 bhgv
// EN: Draw the selected object's incoming and outgoing reference groups.
// RU: Рисовать группы входящих и исходящих ссылок выбранного объекта.


// EN: Paint one directional connector on the graph MovieClip.
// RU: Нарисовать направленную связь на MovieClip графа.
desktopWatchArrow = function(clip, left, right, y) {
    var theme = clip.lineStyle(1, 4941090, 100);
    var moved = clip.moveTo(left, y);
    var drawn = clip.lineTo(right, y);
    var drawn = clip.lineTo(right - 5, y - 4);
    var moved = clip.moveTo(right, y);
    var drawn = clip.lineTo(right - 5, y + 4);
};


// EN: Paint the active identity and adjacency counts above the detailed edge list.
// RU: Показать выбранный номер объекта и число связей над подробным списком.
desktopWatchGraph = function(canvas, watch, width, top) {
    var graph = canvas.createEmptyMovieClip("graph", 5);
    graph._y = top;
    var node = Math.floor(width / 3);
    var center = node + 12;
    var box = _root.paintDesktopSVGRect(graph, center, 5, node - 24, 28, 13290196);
    var left = _root.desktopCodeText(graph, "incoming", 1, 4, 10, node - 15, 17, 2110501);
    left.text = "In " + (!!watch.incoming[watch.focus] * watch.incoming[watch.focus].length);
    var focus = _root.desktopCodeText(graph, "identity", 2, center + 4, 10, node - 30, 17, 2110501);
    focus.text = "#" + watch.focus.substr(1);
    var right = _root.desktopCodeText(graph, "outgoing", 3, 2 * node + 14, 10, width - 2 * node - 15, 17, 2110501);
    var refs = watch.parents[watch.focus];
    var count = 0;
    var at = 0;
    while (Math.max(0, refs.length - at)) {
        count = count + _root.desktopWatchIdentity(refs[at][1]);
        at = at + 1;
    }
    right.text = "Out " + count;
    var connected = _root.desktopWatchArrow(graph, node - 11, center - 3, 19);
    var connected = _root.desktopWatchArrow(graph, 2 * node - 8, 2 * node + 11, 19);
};
