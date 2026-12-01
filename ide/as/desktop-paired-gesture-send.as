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
    }
    return endpoints;
}
