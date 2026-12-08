// Copyright (c) 2026 bhgv
// EN: Exercise clickable edges, formatted hover values and Watch's independent camera.
// RU: Проверить переход по стрелкам, подсказки значений и независимую камеру Watch.


// EN: Follow a real connector and require its target to be revealed without moving either card.
// RU: Перейти по видимой стрелке и проверить показ цели без перестановки карточек.
pairedMovieFollowWatchDisplay = function(watch, pane, from, to) {
    var edges = watch.displayEdges;
    var at = 0;
    var route = false;
    while (at < edges.length && !route) {
        var edge = edges[at];
        if (edge[0][0] == from && edge[2][0] == to) {
            route = edge[3];
        }
        at = at + 1;
    }
    var passed = false;
    if (route) {
        var position = to.position;
        var viewport = pane.watch.displayViewport;
        var point = [];
        point.x = route[2];
        point.y = (route[1] + route[4]) / 2;
        var mapped = viewport.world.localToGlobal(point);
        var hovered = _root.hoverDesktopWatch(pane, point.x, point.y);
        var painted = _root.paintDesktopWatchTip(desktopWatchTip);
        var tip = pane.watch.valueTip.value.text.indexOf(to[1]) >= 0;
        var cleared = _root.clearDesktopWatchTip();
        var followed = _root.pressDesktopWatchDisplay(watch, pane, point.x, point.y);
        if (hovered && tip && followed && watch.selectedDisplay == to && to.position == position &&
            watch.displayX < 0 && !desktopDisplayDrag) {
            var painted = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
            passed = _root.pairedMovieFitWatchDisplay(watch, pane, to);
        }
    }
    return passed;
};


// EN: Fit a deliberately distant card, then select and inspect its value at the resulting scale.
// RU: Вписать отдалённую карточку, затем выбрать и проверить её значение в новом масштабе.
pairedMovieFitWatchDisplay = function(watch, pane, pin) {
    pin.position = [900, 600];
    var position = pin.position;
    var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
    var viewport = pane.watch.displayViewport;
    var fit = pane.watch.displayBar.getInstanceAtDepth(4);
    var point = [];
    point.x = 5;
    point.y = 5;
    var mapped = fit.localToGlobal(point);
    var fitted = _root.pressDesktopWatchDisplay(watch, pane, point.x, point.y);
    var drawn = _root.paintDesktopWatchPane(watch, pane, pane.details, []);
    var world = pane.watch.displayViewport.world;
    var value = [];
    value.x = position[0] + 28;
    value.y = position[1] + desktopWatchDisplayTitle + 8;
    var mapped = world.localToGlobal(value);
    var hit = _root.desktopWatchDisplayHit(pane.watch, value.x, value.y);
    var hovered = _root.hoverDesktopWatch(pane, value.x, value.y);
    var label = desktopWatchTip.label;
    var cleared = _root.clearDesktopWatchTip();
    return fitted && watch.displayScale < 1 && hit[0][0] == pin && hit[1] == 1 &&
        hovered && label.indexOf(pin[1]) == 0 && pin.position == position;
};
