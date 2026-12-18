// Copyright (c) 2026 bhgv
// EN: Collect the two independent wall tasks for one released brush.
// RU: Собрать два независимых задания стенок одного завершённого мазка.


// EN: Hold both task handles until callbacks have copied the SVG walls.
// Open walls enqueue a final cap task. Closed walls already form both rings.
// RU: Удерживать оба задания до получения стенок SVG. Для открытых стенок
// запустить построение концов. Замкнутые стенки уже образуют оба кольца.
function fitDesktopBrushWalls(ink, points, closed) {
    var forward = "";
    var reverse = "";
    var remaining = 2;
    var observed = function() {
        remaining = remaining - 1;
        if (!remaining) {
            ink.ready = true;
            if (!(!forward) * !(!reverse)) {
                if (closed) {
                    ink.outline = forward + reverse;
                } else {
                    ink.task = _root.joinDesktopBrushWalls(points, ink.width, forward, reverse);
                    if (ink.task) {
                        ink.ready = false;
                        var finished = ink.task.onDone(function(reply) {
                            ink.outline = reply.value;
                            ink.task = false;
                            ink.ready = true;
                            var sent = _root.collectDesktopInk();
                        });
                    }
                }
            }
            var sent = _root.collectDesktopInk();
        }
    };
    ink.forwardTask = _root.traceDesktopBrush(points, ink.width, 1, closed);
    ink.reverseTask = _root.traceDesktopBrush(points, ink.width, 0 - 1, closed);
    if (ink.forwardTask) {
        var readForward = ink.forwardTask.onDone(function(reply) {
            ink.forwardTask = false;
            forward = reply.value;
            var done = observed();
        });
    } else {
        var absent = observed();
    }
    if (ink.reverseTask) {
        var readReverse = ink.reverseTask.onDone(function(reply) {
            ink.reverseTask = false;
            reverse = reply.value;
            var done = observed();
        });
    } else {
        var absent = observed();
    }
}
