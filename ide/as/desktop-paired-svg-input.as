// Copyright (c) 2026 bhgv
// EN: Route SDL gestures and shortcuts directly to each SVG pane's worker.
// RU: Направлять жесты SDL и клавиши прямо потоку SVG-панели.


// EN: Return the focused SVG pane when keyboard input belongs to it.
// RU: Вернуть активную SVG-панель, когда клавиатура вводит в неё.
activeDesktopSVG = function() {
    var svg = desktopSVG[desktopSVGActive];
    if (!!desktopFront.getInstanceAtDepth(7).item57 + !!desktopMenuOpen) {
        svg = false;
    }
    return svg;
};


// EN: Raise the selected SVG locally and mirror one focus action.
// RU: Поднять выбранное SVG-окно локально и передать команду фокуса.
focusDesktopSVG = function(svg) {
    if (svg.slot - desktopSVGActive) {
        desktopSVGActive = svg.slot;
        desktopEditorActive = 0;
        desktopShellActive = 0;
        var queued = desktopChromeCommands.push([2, svg.slot, ""]);
        var raised = _root.raiseDesktopWindow(svg.pane, false);
    }
    if (_root.raiseDesktopScenePalette(svg)) {
        var shown = _root.presentDesktopEditor();
    }
};


// EN: Project stage pixels through the pane and camera to bounded page units.
// RU: Преобразовать пиксели сцены через панель и камеру в единицы листа.
mapDesktopSVGPointer = function(svg, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    var pane = svg.pane;
    var placed = pane.globalToLocal(point);
    var paper = svg.paper;
    var scale = svg.scale;
    var u = point.x - paper._x;
    var v = point.y - paper._y;
    var inside = !(Math.max(0, 0 - u) + Math.max(0, u - 1000 * scale) +
        Math.max(0, 0 - v) + Math.max(0, v - 600 * scale));
    var camera = svg.frame[4];
    var effective = scale * camera[0] / 100;
    var px = Math.round(camera[1] + (u - 500 * scale) / effective);
    var py = Math.round(camera[2] + (v - 300 * scale) / effective);
    inside = inside * !(Math.max(0, 0 - px) + Math.max(0, px - 1000) +
        Math.max(0, 0 - py) + Math.max(0, py - 600));
    return [inside, Math.max(0, Math.min(1000, px)), Math.max(0, Math.min(600, py)), effective];
};
