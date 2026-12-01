// Copyright (c) 2026 bhgv
// EN: Recover the owner's saved endpoints if its worker failed.
// RU: При отказе потока использовать координаты, сохранённые владельцем.


function desktopGestureEndpoints(completedGesture) {
    var endpoints = completedGesture.reply.value;
    if (completedGesture.reply.status) {
        desktopWord = completedGesture.sample[0];
        var xWord = _root.encodeDesktopWord();
        desktopWord = completedGesture.sample[1];
        var yWord = _root.encodeDesktopWord();
        endpoints = xWord + yWord;
        if (completedGesture.identity) {
            desktopWord = completedGesture.sequence;
            var serial = _root.encodeDesktopWord();
            desktopWord = completedGesture.startX;
            var originX = _root.encodeDesktopWord();
            desktopWord = completedGesture.startY;
            var originY = _root.encodeDesktopWord();
            desktopWord = completedGesture.mode;
            var contact = _root.encodeDesktopWord();
            endpoints = endpoints + completedGesture.identity + serial + originX + originY + contact;
        }
    }
    return endpoints;
}
