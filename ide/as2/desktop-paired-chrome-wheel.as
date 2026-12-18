// Copyright (c) 2026 bhgv

function wheelDesktopChrome(x, y, hit, left, right, map) {
    var consumed = false;
    if (!hostInput.get("control")) {
        if (left + right * !map) {
            var scrolled = _root.submitDesktopWheel(3 + right, _root.desktopChromeWheelDelta());
            consumed = true;
        } else {
            if (!(hit - 10) * !left * !right * !Math.max(0, 0 - y)) {
                var scrolled = _root.submitDesktopWheel(2, _root.desktopChromeWheelDelta());
                if (desktopCameraPaintTimer) {
                    var scheduled = _root.scheduleDesktopCameraPaintEnd();
                    if (desktopViewportPending) {
                        var receipt = _root.scheduleDesktopViewport();
                    }
                }
                consumed = true;
            }
        }
    }
    return consumed;
}


// EN: Read coalesced wheel lines after the hit has selected the desktop or a shelf.
// RU: Прочитать объединённые строки колеса после выбора стола или полки.
desktopChromeWheelDelta = function() {
    var lines = hostInput.get("wheel");
    if (hostInput.coalesceWheel) {
        lines = hostInput.coalesceWheel();
    }
    return 0 - Math.round(lines * 40 / 3);
};


// EN: Bound the pending wheel destination before waking a worker or scheduling a view.
// RU: Ограничить ожидаемую прокрутку до пробуждения потока или обновления вида.
submitDesktopWheel = function(region, wheel) {
    var lane = desktopChromeWorkers[region];
    var target = lane.wheelTarget;
    if (target == undefined && !lane.pending && !lane.queue.length) {
        target = desktopLocalScroll;
        if (region == 3) {
            target = desktopShelfOffset;
        }
        if (region == 4) {
            target = desktopMenuOffset;
        }
    }
    if (target != undefined) {
        var next = Math.max(0, Math.min(lane.bounds[2], target + wheel));
        wheel = next - target;
        lane.wheelTarget = next;
    }
    if (wheel) {
        var scrolled = _root.submitDesktopChrome(region, [4, 0, wheel, 0]);
    }
};
