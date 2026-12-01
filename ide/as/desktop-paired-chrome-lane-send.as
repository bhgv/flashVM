// Copyright (c) 2026 bhgv

function sendDesktopChromeLane(lane) {
    if (!lane.pending * lane.queue.length) {
        lane.sent = lane.sent + 1;
        lane.pending = true;
        var next = lane.queue.splice(0, 1)[0];
        var posted = lane.offer([lane.sent, next[0], next[1], next[2], next[3], lane.bounds]);
    }
}
