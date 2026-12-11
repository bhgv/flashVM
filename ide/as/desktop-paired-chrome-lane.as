// Copyright (c) 2026 bhgv

function createDesktopChromeLane(region, offer, lane) {
    lane = [];
    lane.queue = [];
    lane.sent = 0;
    lane.bounds = [0, 0, 0, 0, 0];
    lane.offer = offer;
    lane.complete = function(current) {
        lane.pending = false;
        if (!lane.queue.length) {
            lane.wheelTarget = undefined;
        }
        var applied = _root.applyDesktopChromeState(region, current);
        var sent = _root.sendDesktopChromeLane(lane);
    };
    return lane;
}
