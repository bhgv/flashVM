// Copyright (c) 2026 bhgv
// EN: Publish the optional fitted contour alongside the brush completion.
// RU: Передать готовый контур вместе с результатом обработки кисти.

function watchDesktopOutline(ink) {
    var observed = ink.task.onDone(function(reply) {
        ink.ready = true;
        ink.task = false;
        if (reply.value) {
            ink.outline = reply.value;
        } else {
            if (Math.max(0, ink.width - 1)) {
                var curved = _root.fitDesktopCurvedBrush(ink);
            }
        }
        var sent = _root.collectDesktopInk();
    });
}
