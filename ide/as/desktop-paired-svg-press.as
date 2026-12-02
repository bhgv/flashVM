// Copyright (c) 2026 bhgv
// EN: Apply a toolbar or document press to one SVG pane.
// RU: Обработать нажатие кнопки или листа в одной панели SVG.


// EN: Admit a toolbar press immediately or a canvas stroke after its pending tool.
// RU: Принять нажатие кнопки сразу, штрих — после ожидающей смены инструмента.
pressDesktopSVG = function(svg, point, style, x, y, kind, code) {
    var handled = false;
    var tools = svg.pane.getInstanceAtDepth(12);
    var button = tools.getChildDepthAtPoint(x, y);
    if (!button) {
        var zoom = svg.pane.getInstanceAtDepth(9);
        var reset = svg.pane.getInstanceAtDepth(10);
        button = 20 * zoom.hitTest(x, y, false) + 23 * reset.hitTest(x, y, false);
    }
    if (!button * point[0] * svg.toolJobs) {
        desktopSVGWaiting = true;
    }
    if (button + point[0] * !svg.toolJobs) {
        var focus = _root.focusDesktopSVG(svg);
        if (button) {
            var tapped = _root.queueDesktopSVGTool(svg, button, 0, 0);
            desktopSVGRelease = [kind, code];
        } else {
            if (!(style[0] - 1) + !(style[0] - 5)) {
                var ink = _root.beginDesktopSVGInk(svg, point, style);
                desktopInkPointer = [kind, code];
            } else {
                desktopSVGContact = [svg, kind, code];
                var placed = _root.desktopSVGGestureInput(svg, 1, point);
            }
        }
        handled = true;
    }
    return handled;
};
