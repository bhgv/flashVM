// Copyright (c) 2026 bhgv
// EN: Return a detached brush result to its own release transaction.
// RU: Вернуть результат отдельного потока тому же завершённому мазку.

function watchDesktopBrush(ink) {
    var observed = ink.task.onDone(function(reply) {
        ink.ready = true;
        ink.points = reply.value;
        ink.task = false;
        if (ink.points) {
            ink.task = _root.outlineDesktopBrush(ink.points, ink.width);
            if (ink.task) {
                ink.ready = false;
                var subscribed = _root.watchDesktopOutline(ink);
            }
        }
        var sent = _root.collectDesktopInk();
    });
}
