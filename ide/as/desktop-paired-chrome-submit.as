// Copyright (c) 2026 bhgv

function submitDesktopChrome(region, input) {
    desktopMenuPending = desktopMenuPending + !(region - 4) * !(input[0] - 8);
    var lane = desktopChromeWorkers[region];
    if (input[0] != 4) {
        lane.wheelTarget = undefined;
    }
    var last = lane.queue.length - 1;
    var same = Math.max(0, last + 1) * !(lane.queue[last][0] - input[0]);
    if (same * (!(input[0] - 2) + !(input[0] - 5) + !(input[0] - 6))) {
        lane.queue[last] = input;
    } else {
        if (same && input[0] == 4 && lane.queue[last][2] * input[2] > 0) {
            lane.queue[last][2] = lane.queue[last][2] + input[2];
        } else {
            var queued = lane.queue.push(input);
            desktopCameraPending = desktopCameraPending + !(region - 2) *
                (!(input[0] - 3) + !(input[0] - 4) + !(input[0] - 10));
        }
    }
    var sent = _root.sendDesktopChromeLane(lane);
}
