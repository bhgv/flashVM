// Copyright (c) 2026 bhgv
// EN: Keep menu layout and commands on a separate AS thread.
// RU: Обрабатывать раскладку и команды меню в отдельном потоке AS.

function createDesktopMenuWorker(region, actions, command, response, lane) {
    var launchChromeMenu = asinc function() {
        var handled = 0;
        var y = 0;
        var startY = 0;
        var originY = 0;
        var open = 0;
        while (true) {
            while (!command + !(command[0] - handled)) {
                var waking = Async.wait();
            }
            var input = command;
            handled = input[0];
            var op = input[1];
            var py = input[3];
            var hit = input[4];
            var limit = input[5][2];
            var top = input[5][4];
            var verb = 0;
            var value = 0;
            if (!(op - 1)) {
                startY = py;
                originY = y;
            }
            if (!(op - 2) + !(op - 3)) {
                y = originY + startY - py;
            }
            if (!(op - 4)) {
                y = y + py;
            }
            y = Math.max(0, Math.min(limit, y));
            var body = [];
            if (!(op - 8)) {
                if (Math.max(0, hit - 71)) {
                    if (open) {
                        value = actions[open][hit - 72] * 1;
                        verb = !(!value);
                    }
                    open = 0;
                } else {
                    var palette = Math.max(0, actions[hit].length - 1);
                    if (hit * palette * (open - hit)) {
                        open = hit;
                    } else {
                        if (hit * !palette) {
                            value = actions[hit][0] * 1;
                            verb = 1;
                        }
                        open = 0;
                    }
                }
            }
            if (open) {
                var anchor = 56 + (open - 1) * 32 - y;
                if (Math.max(0, 48 - anchor) + Math.max(0, anchor + 27 - top)) {
                    open = 0;
                } else {
                    body = [anchor, input[5][0], input[5][1]];
                }
            }
            response = [handled, 0, y, open, body, verb, value, !(op - 8)];
        }
    };
    lane = _root.createDesktopChromeLane(region, function(message) {
        command = message;
    }, false);
    var subscribed = response.onChangeVarAsinc(function(previous, current) {
        var applied = lane.complete(current);
    });
    lane.task = launchChromeMenu();
    return lane;
}
