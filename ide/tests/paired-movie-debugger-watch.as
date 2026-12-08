// Copyright (c) 2026 bhgv
// EN: Inspect and navigate the copied Watch graph created by the real paused movie.
// RU: Проверять и обходить копию графа Watch от остановленного ролика.


// EN: Find the exact named field in a copied frame or object.
// RU: Найти поле по точному имени в копии кадра или объекта.
pairedMovieDebugField = function(watch, parent, name) {
    var fields = watch.parents[parent];
    var result = false;
    var at = 0;
    while (!result * Math.max(0, fields.length - at)) {
        var field = fields[at];
        if (!field[3].indexOf(name) * !(field[3].length - name.length)) {
            result = field;
        }
        at = at + 1;
    }
    return result;
};


// EN: Follow an actual graph node in the pane and keep the chosen local for source navigation.
// RU: Перейти по узлу графа в окне и выбрать локальную переменную для перехода в исходник.
pairedMovieDebugGraph = function(watch) {
    var payload = _root.pairedMovieDebugField(watch, watch.sceneTarget, "payload");
    var alias = _root.pairedMovieDebugField(watch, watch.sceneTarget, "alias");
    var cycle = _root.pairedMovieDebugField(watch, payload[1], "self");
    var local = _root.pairedMovieDebugField(watch, "f0", "total");
    var ready = !!payload * !alias[1].indexOf(payload[1]) * !cycle[1].indexOf(payload[1]) *
        !(watch.incoming[payload[1]].length - 3) * !(local[4] * 1 - 7);
    if (ready) {
        var pane = watch.window.pane;
        watch.mode = 1;
        watch.focus = payload[1];
        var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
        var down = [];
        down.x = 10;
        down.y = 24;
        var converted = pane.watch.graph.nodes.localToGlobal(down);
        var clicked = _root.desktopWatchClick(watch, pane, down.x, down.y);
        ready = !watch.focus.indexOf(watch.sceneTarget) * !(watch.focus.length - watch.sceneTarget.length);
        watch.mode = 0;
        watch.symbol = local[6];
        watch.sceneSymbol = false;
        var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
    }
    return ready;
};
