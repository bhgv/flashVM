// Copyright (c) 2026 bhgv
// EN: Schedule the curved brush pipeline without blocking the movie owner.
// RU: Запланировать построение кривого мазка без ожидания в потоке фильма.


// EN: Simplify and check the copied centerline before launching parallel walls.
// Keep the timed/smoothed samples available when the sweep requires Boolean work.
// RU: Упростить и проверить копию осевой линии перед параллельной обработкой
// стенок. Сохранить сглаженные точки для мазков, требующих булевой обработки.
function fitDesktopCurvedBrush(ink) {
    ink.task = _root.simplifyDesktopBrush(ink.points);
    if (ink.task) {
        ink.ready = false;
        var simplified = ink.task.onDone(function(reply) {
            var points = reply.value;
            ink.task = false;
            ink.ready = true;
            if (points) {
                ink.task = _root.checkDesktopBrush(points, ink.width);
                if (ink.task) {
                    ink.ready = false;
                    var checked = ink.task.onDone(function(result) {
                        ink.task = false;
                        ink.ready = true;
                        if (result.value) {
                            ink.ready = false;
                            var fit = _root.fitDesktopBrushWalls(ink, points, result.value - 1);
                        }
                        var sent = _root.collectDesktopInk();
                    });
                }
            }
            var sent = _root.collectDesktopInk();
        });
    }
}
