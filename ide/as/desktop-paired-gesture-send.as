// Copyright (c) 2026 bhgv
// EN: Recover the owner's copied state if its background encoder failed.
// RU: При отказе фонового кодировщика использовать копию состояния владельца.


function desktopGestureEndpoints(completedGesture) {
    var endpoints = completedGesture.reply.value;
    if (completedGesture.reply.status) {
        if (completedGesture.key) {
            desktopWord = completedGesture.key;
            var pane = _root.encodeDesktopWord();
            desktopWord = completedGesture.x;
            var xWord = _root.encodeDesktopWord();
            desktopWord = completedGesture.y;
            var yWord = _root.encodeDesktopWord();
            desktopWord = completedGesture.focus;
            var focus = _root.encodeDesktopWord();
            desktopWord = completedGesture.hidden;
            var hidden = _root.encodeDesktopWord();
            desktopWord = completedGesture.zoom;
            var zoom = _root.encodeDesktopWord();
            desktopWord = completedGesture.sequence;
            var serial = _root.encodeDesktopWord();
            endpoints = pane + xWord + yWord + focus + hidden + zoom + serial;
        } else {
            desktopWord = completedGesture.sample[0];
            var width = _root.encodeDesktopWord();
            desktopWord = completedGesture.sample[1];
            var height = _root.encodeDesktopWord();
            endpoints = width + height;
        }
    }
    return endpoints;
}
