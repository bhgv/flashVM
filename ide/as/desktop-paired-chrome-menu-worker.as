// Copyright (c) 2026 bhgv
// EN: Keep menu layout and commands on a separate AS thread.
// RU: Обрабатывать раскладку и команды меню в отдельном потоке AS.

// EN/RU: Pack menu geometry from one captured shelf state / Рассчитать геометрию меню по состоянию полки.
desktopMenuLayout = function(open, y, settings, actions) {
    var body = [];
    var anchor = 8 + (open - 1) * 32 - y;
    var top = settings[4];
    if (open && anchor >= 0 && anchor + 27 <= top) {
        var height = settings[1];
        var columns = 3 + (height < 340);
        var count = actions[open].length;
        var legend = 0;
        if (open == 1 && height >= 300) {
            legend = 72;
        }
        var step = 49;
        if (open == 4) {
            step = 66;
        }
        if (open == 5) {
            step = 92;
        }
        if (open == 6) {
            step = 108;
            columns = 1;
        }
        var width = Math.min(count, columns) * step + 11;
        var tall = Math.ceil(count / columns) * 32 + 11 + legend;
        body = [settings[0] - 66 - width, Math.max(0, Math.min(anchor - 8, height - 8 - tall)),
            width, tall, anchor, columns, legend, step];
    }
    return body;
};

createDesktopMenuWorker = function(region, actions, command, response, lane) {
    var launchChromeMenu = asinc function(layout) {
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
            var body = layout(open, y, input[5], actions);
            open = open * !!body.length;
            response = [handled, 0, y, open, body, verb, value, !(op - 8)];
        }
    };
    lane = _root.createDesktopChromeLane(region, function(message) {
        command = message;
    }, false);
    var subscribed = response.onChangeVarAsinc(function(previous, current) {
        var applied = lane.complete(current);
    });
    lane.task = launchChromeMenu(_root.desktopMenuLayout);
    return lane;
};
