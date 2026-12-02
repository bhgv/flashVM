// Copyright (c) 2026 bhgv
// EN: Apply a toolbar or document press to one SVG pane.
// RU: Обработать нажатие кнопки или листа в одной панели SVG.


// EN: Admit a toolbar press immediately or a canvas stroke after its pending tool.
// RU: Принять нажатие кнопки сразу, штрих — после ожидающей смены инструмента.
pressDesktopSVG = function(svg, point, style, x, y, kind, code) {
    var handled = false;
    var tools = svg.pane.getInstanceAtDepth(12);
    var button = tools.getChildDepthAtPoint(x, y);
    var entry = svg.pane.getInstanceAtDepth(13);
    var editing = !!entry * entry.hitTest(x, y, false);
    var scene = _root.desktopSVGSceneHit(svg, x, y) * !editing;
    if (editing) {
        button = 33;
    }
    if (!button) {
        var zoom = svg.pane.getInstanceAtDepth(9);
        var reset = svg.pane.getInstanceAtDepth(10);
        button = 20 * zoom.hitTest(x, y, false) + 23 * reset.hitTest(x, y, false);
    }
    if (!button * !scene * point[0] * (svg.toolJobs + !!svg.sceneImport)) {
        desktopSVGWaiting = true;
    }
    if (button + scene + point[0] * !desktopSVGWaiting) {
        var focus = _root.focusDesktopSVG(svg);
        if (button - 33) {
            var closed = _root.closeDesktopSVGId(svg);
        }
        if (scene) {
            var action = _root.pressDesktopSVGScene(svg, scene);
            desktopSVGRelease = [kind, code];
        } else {
            if (button) {
                var ended = _root.stopDesktopSVGTest(svg);
                if (!(button - 33)) {
                    var opened = _root.openDesktopSVGId(svg);
                } else {
                    var tapped = _root.queueDesktopSVGTool(svg, button, 0, 0);
                }
                desktopSVGRelease = [kind, code];
            } else {
                if (svg.sceneTesting) {
                    var preview = _root.pressDesktopSVGMovie(svg, point, kind, code);
                } else {
                    var stopped = _root.stopDesktopSVGPlayback(svg);
                    var view = svg.frame[9];
                    if (!view[2][view[1]][1]) {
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
                }
            }
        }
        handled = true;
    }
    return handled;
};
