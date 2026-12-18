// Copyright (c) 2026 bhgv
// EN: Give each independent floating window its own ActionScript placement worker.
// RU: Выделить каждому плавающему окну собственный поток размещения ActionScript.


// EN: Keep a window-local placement mailbox over the life of the window.
// RU: Сохранять очередь размещения на всё время жизни окна.
createDesktopFloatingWorker = function(accept) {
    var command = false;
    var response = false;
    var process = asinc function() {
        // EN: Rank candidates against the edges of existing windows by overlap, then distance.
        // RU: Оценить позиции у границ существующих окон по перекрытию, затем расстоянию.
        var findPosition = function(layout) {
            var rectangles = layout[0];
            var limits = layout[1];
            var origin = layout[2];
            var wide = layout[3];
            var high = layout[4];
            // EN: Measure coverage against the copied geometry.
            // RU: Измерить перекрытие по скопированной геометрии.
            var overlap = function(rectangles, x, y, wide, high) {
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
            var x = Math.max(limits[0], Math.min(limits[1], origin[0]));
            var y = Math.max(limits[2], Math.min(limits[3], origin[1]));
            var best = [x, y];
            var cover = overlap(rectangles, x, y, wide, high);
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
                    var area = overlap(rectangles, px, py, wide, high);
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
        var handled = 0;
        while (true) {
            var job = command;
            if (!!job * Math.max(0, job[0] - handled)) {
                handled = job[0];
                var point = findPosition(job[1]);
                response = [handled, point[0], point[1]];
            } else {
                var waited = Async.wait();
            }
        }
    };
    var worker = [];
    worker.sequence = 0;
    var watched = response.onChangeVarAsinc(function(previous, current) {
        var x = current[1];
        var y = current[2];
        if (worker.task && current[0] == worker.sequence && x + 1 > x && y + 1 > y) {
            worker.pending = false;
            var applied = accept(x, y);
        }
    });
    worker.place = function(layout) {
        worker.sequence = worker.sequence + 1;
        worker.pending = true;
        command = [worker.sequence, layout];
    };
    worker.close = function() {
        if (worker.task) {
            var cancelled = worker.task.cancel();
            worker.task = false;
        }
    };
    worker.task = process();
    var finished = worker.task.onDone(function(result) {
        worker.task = false;
        worker.pending = false;
        var removed = response.onChangeVarAsinc(null);
    });
    return worker;
};


// EN: Compute placement in this window's worker. The scene owner can bind the
// window at the provisional position, then apply the result if it is still current.
// RU: Вычислить позицию в потоке этого окна. Владелец сцены может привязать
// окно во временной позиции, затем применить результат, пока он актуален.
startDesktopFloatingWindowPlacement = function(window, parent, x, y, keepBody) {
    var layout = _root.captureDesktopFloatingPlacement(parent, x, y, window.width, window.height, keepBody);
    var limits = layout[1];
    var origin = layout[2];
    window.x = Math.round(Math.max(limits[0], Math.min(limits[1], origin[0])));
    window.y = Math.round(Math.max(limits[2], Math.min(limits[3], origin[1])));
    var initialX = window.x;
    var initialY = window.y;
    var worker = _root.createDesktopFloatingWorker(function(x, y) {
        if (!window.closed && !window.maximized && window.x == initialX && window.y == initialY &&
            desktopActiveDrag.note != window && desktopActiveDrag.clipCode != window &&
            desktopNotePointer[0] != window && desktopClipPointer[0] != window &&
            x >= limits[0] && x <= limits[1] && y >= limits[2] && y <= limits[3]) {
            var nextX = Math.round(x);
            var nextY = Math.round(y);
            if (nextX != initialX || nextY != initialY) {
                if (window.pane) {
                    var moved = _root.placeDesktopFloatingPane(window, nextX, nextY, desktopFrontWidth, desktopFrontHeight);
                    var shown = _root.presentDesktopEditor(window.pane, true);
                } else {
                    window.x = nextX;
                    window.y = nextY;
                }
            }
        }
    });
    window.layoutWorker = worker;
    var submitted = worker.place(layout);
};
