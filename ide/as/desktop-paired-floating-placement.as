// Copyright (c) 2026 bhgv
// EN: Place new floating windows against the committed desktop geometry.
// RU: Размещать новые плавающие окна по опубликованной геометрии рабочего стола.


// EN: Copy the visible pane bounds into the floating layer's table coordinates.
// RU: Скопировать границы видимой панели в координаты плавающего слоя.
desktopWindowRect = function(pane, layer) {
    var rect = false;
    if (pane && pane._visible && pane._hitWidth && pane._hitHeight) {
        var first = [];
        first.x = 0;
        first.y = 0;
        var last = [];
        last.x = pane._hitWidth;
        last.y = pane._hitHeight;
        var start = pane.localToGlobal(first);
        var end = pane.localToGlobal(last);
        var top = layer.globalToLocal(first);
        var bottom = layer.globalToLocal(last);
        rect = [first.x, first.y, last.x, last.y];
    }
    return rect;
};


// EN: Register a live floating pane for placement without enumerating vacant depths.
// RU: Зарегистрировать плавающую панель для размещения без перебора пустых глубин.
createDesktopFloatingPane = function(layer, name) {
    var pane = layer.createEmptyMovieClip(name, Math.max(1, layer.getNextHighestDepth()));
    if (!layer.placementPanes) {
        layer.placementPanes = [];
    }
    var registered = layer.placementPanes.push(pane);
    return pane;
};


// EN: Remove exactly this window from placement and from the display tree.
// RU: Снять конкретное окно с учёта размещения и из дерева сцены.
removeDesktopFloatingPane = function(pane) {
    if (pane) {
        var panes = pane._parent.placementPanes;
        var index = 0;
        while (index < panes.length && panes[index] != pane) {
            index = index + 1;
        }
        if (index < panes.length) {
            var removed = panes.splice(index, 1);
        }
        var removed = pane.removeMovieClip();
    }
};


// EN: Collect visible window roots and live floating panes only when opening a window.
// RU: Собрать видимые корни и плавающие панели только при открытии окна.
desktopOccupiedWindows = function(layer) {
    var rectangles = [];
    var index = 1;
    while (index <= 28) {
        var bounds = _root.desktopWindowRect(_root.desktopRootWindow(index), layer);
        if (bounds) {
            var stored = rectangles.push(bounds);
        }
        index = index + 1;
    }
    index = 0;
    var panes = layer.placementPanes;
    while (index < panes.length) {
        var bounds = _root.desktopWindowRect(panes[index], layer);
        if (bounds) {
            var stored = rectangles.push(bounds);
        }
        index = index + 1;
    }
    return rectangles;
};


// EN: Copy placement geometry into values that can cross a worker boundary.
// RU: Скопировать геометрию размещения в значения для передачи рабочему потоку.
captureDesktopFloatingPlacement = function(owner, x, y, wide, high, keepBody) {
    var layer = desktopFront.windows.floatingCode;
    var active = desktopEditors[desktopEditorActive] || desktopSVG[desktopSVGActive];
    var anchor = _root.desktopWindowRect(owner || active.pane, layer);
    var preferred = _root.desktopCodeLocal(layer, x, y);
    var first = _root.desktopCodeLocal(layer, 84, 0);
    var last = _root.desktopCodeLocal(layer, desktopFrontWidth - 68, desktopFrontHeight - 32 + 20 * !!keepBody);
    var upper = Math.max(0, first.y);
    var lower = Math.max(upper, last.y - high * !!keepBody);
    var limits = [first.x, Math.max(first.x, last.x - wide), upper, lower];
    var origin = [preferred.x, preferred.y];
    if (anchor) {
        origin = [anchor[0], anchor[1]];
    }
    var rectangles = _root.desktopOccupiedWindows(layer);
    return [rectangles, limits, origin, wide, high];
};
