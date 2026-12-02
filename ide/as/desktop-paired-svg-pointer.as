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
    consumed = _root.releaseDesktopSVGMovie(kind, code, phase, down, x, y);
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
    if (!consumed * !!svg * (pointer * down + zoomInput) * !svg.frame) {
        desktopSVGWaiting = true;
    }
    if (!consumed * !!svg.frame * !svg.closed * !desktopSVGWaiting) {
        var point = _root.mapDesktopSVGPointer(svg, x, y);
        if (svg.sceneTesting) {
            point = _root.mapDesktopSVGTestPointer(svg, x, y);
        }
        var style = svg.frame[3];
        if (pointer * down) {
            consumed = _root.pressDesktopSVG(svg, point, style, x, y, kind, code);
        }
        var pinch = !(kind - 8) * (!(code - 4) + !(code - 5));
        if (zoomInput * point[0] * svg.toolJobs * !svg.sceneTesting) {
            desktopSVGWaiting = true;
        }
        if ((!(kind - 3) + pinch) * point[0] * !(style[0] - 8) * !svg.toolJobs * !svg.sceneTesting) {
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
