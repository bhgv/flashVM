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


// EN: Focus the SVG pane. A captured stroke keeps the companion palette at
// its current depth while motion is being drawn.
// RU: Передать фокус SVG-панели. Во время мазка оставить палитру
// на текущей глубине.
focusDesktopSVG = function(svg, drawing) {
    if (svg.slot - desktopSVGActive) {
        desktopSVGActive = svg.slot;
        desktopEditorActive = 0;
        desktopShellActive = 0;
        var focused = _root.mirrorDesktopLocalFocus(svg.pane, svg.slot);
    }
    if (!drawing && _root.raiseDesktopScenePalette(svg)) {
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
    var u = point.x - paper._x;
    var v = point.y - paper._y;
    var view = _root.desktopSVGRulerLayout(svg);
    var inside = !(Math.max(0, 0 - u) + Math.max(0, u - view[0]) +
        Math.max(0, 0 - v) + Math.max(0, v - view[1]));
    var px = Math.round(view[3] + u / view[2]);
    var py = Math.round(view[4] + v / view[2]);
    inside = inside * !(Math.max(0, 0 - 4000 - px) + Math.max(0, px - 5000) +
        Math.max(0, 0 - 2400 - py) + Math.max(0, py - 3000));
    return [inside, Math.max(0 - 4000, Math.min(5000, px)), Math.max(0 - 2400, Math.min(3000, py)), view[2]];
};
