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
    index = 1;
    var limit = layer.getNextHighestDepth();
    while (index < limit) {
        var pane = layer.getInstanceAtDepth(index);
        var bounds = _root.desktopWindowRect(pane, layer);
        if (bounds) {
            var stored = rectangles.push(bounds);
        }
        index = index + 1;
    }
    return rectangles;
};


// EN: Measure coverage of this proposed window against the copied geometry.
// RU: Измерить перекрытие предлагаемого окна по скопированной геометрии.
desktopWindowCover = function(rectangles, x, y, wide, high) {
    var area = 0;
    var index = 0;
    while (index < rectangles.length) {
        var rect = rectangles[index];
        area = area + Math.max(0, Math.min(rect[2], x + wide) - Math.max(rect[0], x)) *
            Math.max(0, Math.min(rect[3], y + high) - Math.max(rect[1], y));
        index = index + 1;
    }
    return area;
};


// EN: Find a nearby uncovered position for a new floating window, keeping its title reachable.
// RU: Найти свободное место рядом для нового плавающего окна, сохранив доступный заголовок.
placeNewDesktopFloating = function(owner, x, y, wide, high) {
    var layer = desktopFront.windows.floatingCode;
    var active = desktopEditors[desktopEditorActive] || desktopSVG[desktopSVGActive];
    var anchor = _root.desktopWindowRect(owner || active.pane, layer);
    var preferred = _root.desktopCodeLocal(layer, x, y);
    var first = _root.desktopCodeLocal(layer, 84, 0);
    var last = _root.desktopCodeLocal(layer, desktopFrontWidth - 68, desktopFrontHeight - 32);
    var limits = [first.x, Math.max(first.x, last.x - wide), Math.max(0, first.y), Math.max(0, last.y)];
    var origin = [preferred.x, preferred.y];
    if (anchor) {
        origin = [anchor[0], anchor[1]];
    }
    var rectangles = _root.desktopOccupiedWindows(layer);
    return _root.bestDesktopFloatingPosition(rectangles, limits, origin, wide, high);
};


// EN: Rank candidates against the edges of existing windows by overlap, then distance.
// RU: Оценить позиции у границ существующих окон по перекрытию, затем расстоянию.
bestDesktopFloatingPosition = function(rectangles, limits, origin, wide, high) {
    var x = Math.max(limits[0], Math.min(limits[1], origin[0]));
    var y = Math.max(limits[2], Math.min(limits[3], origin[1]));
    var best = [x, y];
    var cover = _root.desktopWindowCover(rectangles, x, y, wide, high);
    var distance = 0;
    var index = 0;
    while (index < rectangles.length) {
        var rect = rectangles[index];
        var xs = [rect[0] - wide - 12, rect[2] + 12, rect[0], rect[0], x, x];
        var ys = [y, y, rect[1] - high - 12, rect[3] + 12, rect[1] - high - 12, rect[3] + 12];
        var edge = 0;
        while (edge < xs.length) {
            var px = Math.max(limits[0], Math.min(limits[1], xs[edge]));
            var py = Math.max(limits[2], Math.min(limits[3], ys[edge]));
            var area = _root.desktopWindowCover(rectangles, px, py, wide, high);
            var dx = px - x;
            var dy = py - y;
            var travel = dx * dx + dy * dy;
            if (area < cover || (area == cover && travel < distance)) {
                best = [px, py];
                cover = area;
                distance = travel;
            }
            edge = edge + 1;
        }
        index = index + 1;
    }
    return best;
};
