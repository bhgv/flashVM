// Copyright (c) 2026 bhgv
// EN: Route SDL gestures and shortcuts directly to each SVG pane's worker.
// RU: Направлять жесты SDL и клавиши прямо потоку SVG-панели.


// EN: Queue one ordered point and replace stale adjacent motion work.
// RU: Поставить точку в очередь и заменить устаревшие соседние движения.
desktopSVGGestureInput = function(svg, phase, point) {
    var radius = Math.max(2, 14 / point[3]);
    var message = ["point", phase, point[1], point[2], radius, hostInput.get("control"),
        svg.drawWidth / svg.scale, svg.drawHeight / svg.scale];
    message[8] = point[3];
    var previous = svg.queue[svg.queue.length - 1];
    if (previous) {
        if (!(phase - 2) * !previous[0][0].indexOf("point") * !(previous[0][1] - 2)) {
            previous[0] = message;
        } else {
            var queued = _root.queueDesktopEditorJob(svg, message, false);
        }
    } else {
        var queued = _root.queueDesktopEditorJob(svg, message, false);
    }
};

// EN: Keep canvas input behind the latest tool reply. Style and camera
// changes are independent of geometry already sampled with the old tool.
// RU: Дождаться смены инструмента перед вводом на листе. Стиль и камера
// не влияют на уже набранные точки прежнего инструмента.
queueDesktopSVGTool = function(svg, code, x, y) {
    svg.toolJobs = svg.toolJobs + 1;
    var independent = !!(Math.max(0, 5 - code) + Math.max(0, code - 6) * !Math.max(0, code - 16) +
        Math.max(0, code - 17) * !Math.max(0, code - 23));
    var queued = _root.queueDesktopEditorJob(svg, ["tool", code, x, y], function(result) {
        svg.toolJobs = svg.toolJobs - 1;
        if ((!(code - 5) + !(code - 6)) * !(svg.sceneTab - 2) * (result[6] - svg.frame[6])) {
            var frame = result[9][0];
            var origin = svg.timelineOrigin;
            var columns = svg.scenePalette.timelineGrid[1];
            if ((frame - svg.frame[9][0]) *
                (Math.max(0, origin - frame) + Math.max(0, frame - origin - columns + 1))) {
                var revealed = _root.revealDesktopSVGTimelineFrame(svg, frame);
            }
        }
        var updated = _root.applyDesktopSVG(svg, result);
    }, independent);
};


// EN: Bind the live vector preview to one pane's style and camera.
// RU: Привязать векторный предпросмотр к стилю и камере панели.
beginDesktopSVGInk = function(svg, point, style) {
    desktopPointerPane = svg.pane;
    desktopPointerId = _root.desktopEditorWord(svg.slot);
    desktopPointerOffset = point[1] + 4000 + 9001 * (point[2] + 2400);
    desktopPointerTime = hostInput.get("timeMs");
    desktopPointerScale = point[3];
    desktopVectorPointerScale = svg.scale;
    var camera = svg.frame[4];
    desktopPointerCamera = _root.desktopEditorWord(camera[0]) + _root.desktopEditorWord(camera[1]) +
        _root.desktopEditorWord(camera[2]);
    desktopInkStyle = _root.desktopEditorWord(svg.base) + _root.desktopEditorWord(style[1]) +
        _root.desktopEditorWord(style[2]) + style[0];
    desktopInkTool = style[0];
    var mapped = _root.placeDesktopVectorPointer();
    var started = _root.startDesktopInk();
};
