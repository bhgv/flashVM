// Copyright (c) 2026 bhgv
// EN: Publish the optional fitted contour alongside the brush completion.
// RU: Передать готовый контур вместе с результатом обработки кисти.

function watchDesktopOutline(ink) {
    var observed = ink.task.onDone(function(reply) {
        ink.ready = true;
        ink.outline = reply.value;
        ink.task = false;
        var sent = _root.collectDesktopInk();
    });
}
