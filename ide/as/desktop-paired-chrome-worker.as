// Copyright (c) 2026 bhgv
// EN: Run each shelf and the table on its own sleeping AS thread.
// RU: Обрабатывать каждую полку и стол в отдельном ожидающем потоке AS.

function createDesktopChromeWorker(region, command, response, lane) {
    var launchChromeScroll = asinc function() {
        var handled = 0;
        var x = 0;
        var y = 0;
        var startX = 0;
        var startY = 0;
        var originX = 0;
        var originY = 0;
        var moved = false;
        var table = !(region - 2);
        while (true) {
            while (!command + !(command[0] - handled)) {
                var waking = Async.wait();
            }
            var input = command;
            handled = input[0];
            var op = input[1];
            var px = input[2];
            var py = input[3];
            var hit = input[4];
            var priorY = y;
            var limit = input[5][2];
            var verb = 0;
            var value = 0;
            if (!(op - 1)) {
                startX = px;
                startY = py;
                originX = x;
                originY = y;
                moved = false;
            }
            if (!(op - 2) + !(op - 3)) {
                var dx = px - startX;
                var dy = py - startY;
                moved = moved + Math.max(0, Math.abs(dy) - 4) + table * Math.max(0, Math.abs(dx) - 4);
                if (moved) {
                    x = originX + dx * table;
                    y = originY - dy;
                }
                if (!(op - 3) * !moved * hit * !table) {
                    verb = 2;
                    value = hit;
                }
            }
            if (!(op - 4)) {
                y = y + py;
            }
            if (Math.max(0, op - 4)) {
                x = px;
                y = py;
            }
            x = Math.max(0 - 4096, Math.min(4096, x)) * table;
            y = Math.max(0, Math.min(limit, y));
            var finished = !(op - 3) + !(op - 4) + !(op - 10);
            var commit = table && finished && (op != 3 || moved) && (op != 4 || priorY != y);
            response = [handled, x, y, 0, finished, verb, value, commit];
        }
    };
    lane = _root.createDesktopChromeLane(region, function(message) {
        command = message;
    }, false);
    var subscribed = response.onChangeVarAsinc(function(previous, current) {
        var applied = lane.complete(current);
    });
    lane.task = launchChromeScroll();
    return lane;
}
