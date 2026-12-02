// Copyright (c) 2026 bhgv
// EN: Route SDL gestures and shortcuts directly to each SVG pane's worker.
// RU: Направлять жесты SDL и клавиши прямо потоку SVG-панели.


// EN: Claim offered pointer transitions for the active local SVG contact.
// RU: Принять события указателя, относящиеся к локальному захвату SVG.
routeDesktopSVGInput = function(kind, code, phase) {
    var consumed = false;
    var svg = desktopPointerPane._desktopVector;
    var gesture = desktopSVGContact;
    var pointer = !(kind - 2) * !(code - 1);
    var zoomInput = !(kind - 3) + !(kind - 8) * (!(code - 4) + !(code - 5));
    var down = !(kind - 2) * !(phase - 2) + !(kind - 8) * !(phase - 1);
    var x = desktopPointerX;
    var y = desktopPointerY;
    if (desktopSVGRelease) {
        if (!(kind - desktopSVGRelease[0]) * !(code - desktopSVGRelease[1]) * !down) {
            consumed = true;
            if (!(phase - 3)) {
                desktopSVGRelease = false;
            }
        }
    }
    if (gesture) {
        var captured = gesture[0];
        if (!captured.closed * !(kind - gesture[1]) * !(code - gesture[2]) * !down) {
            var point = _root.mapDesktopSVGPointer(captured, x, y);
            var input = _root.desktopSVGGestureInput(captured, 2 + !(phase - 3), point);
            consumed = true;
            if (!(phase - 3)) {
                desktopSVGContact = false;
            }
        }
        if (!(kind - 8) * !(code - 6)) {
            var cancelled = _root.queueDesktopEditorJob(captured, ["cancel"], false);
            desktopSVGContact = false;
            consumed = true;
        }
    }
    if (!consumed * !!svg * (pointer * down + zoomInput) * (!svg.frame + svg.toolJobs)) {
        desktopSVGWaiting = true;
    }
    if (!consumed * !!svg.frame * !svg.closed * !desktopSVGWaiting) {
        var point = _root.mapDesktopSVGPointer(svg, x, y);
        var style = svg.frame[3];
        if (pointer * down) {
            var tools = svg.pane.getInstanceAtDepth(12);
            var button = tools.getChildDepthAtPoint(x, y);
            if (!button) {
                var zoom = svg.pane.getInstanceAtDepth(9);
                var reset = svg.pane.getInstanceAtDepth(10);
                button = 20 * zoom.hitTest(x, y, false) + 23 * reset.hitTest(x, y, false);
            }
            if (button + point[0]) {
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
                consumed = true;
            }
        }
        var pinch = !(kind - 8) * (!(code - 4) + !(code - 5));
        if ((!(kind - 3) + pinch) * point[0] * !(style[0] - 8)) {
            var wheel = hostInput.get("wheel");
            var zoomed = _root.queueDesktopSVGTool(svg,
                21 + !pinch * !!Math.max(0, 0 - wheel) + pinch * !(code - 5), point[1], point[2]);
            consumed = true;
        }
        if (!(kind - 8) * !(code - 2) * point[0]) {
            consumed = true;
        }
    }
    if (consumed) {
        consumed = hostInput.accept();
    }
    return consumed;
};
