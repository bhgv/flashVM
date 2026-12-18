// Copyright (c) 2026 bhgv
// EN: Frame the copied state when the channel grants credit.
// RU: Подготовить кадр по копии состояния при готовности канала.


// EN: Use a finished encoding when available. Credit can arrive before a
// worker publishes, so the owner can encode the same immutable numeric input.
// RU: Использовать готовую кодировку. Если канал уже готов, а поток ещё
// ничего не опубликовал, владелец кодирует ту же копию чисел.
function desktopGestureEndpoints(gesture) {
    var reply = gesture.reply;
    var endpoints = "";
    if (reply) {
        if (!reply.status) {
            endpoints = reply.value;
        }
    }
    if (!endpoints) {
        if (gesture.key) {
            desktopWord = gesture.key;
            var pane = _root.encodeDesktopWord();
            desktopWord = gesture.x;
            var xWord = _root.encodeDesktopWord();
            desktopWord = gesture.y;
            var yWord = _root.encodeDesktopWord();
            desktopWord = gesture.focus;
            var focus = _root.encodeDesktopWord();
            desktopWord = gesture.hidden;
            var hidden = _root.encodeDesktopWord();
            desktopWord = gesture.zoom;
            var zoom = _root.encodeDesktopWord();
            desktopWord = gesture.sequence;
            var serial = _root.encodeDesktopWord();
            endpoints = pane + xWord + yWord + focus + hidden + zoom + serial;
        } else {
            desktopWord = gesture.sample[0];
            var width = _root.encodeDesktopWord();
            desktopWord = gesture.sample[1];
            var height = _root.encodeDesktopWord();
            endpoints = width + height;
        }
    }
    return endpoints;
}
