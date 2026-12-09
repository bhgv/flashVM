// Copyright (c) 2026 bhgv
// EN: Convert copied minimap pixels into a table camera request.
// RU: Переводить пиксели мини-карты в запрос камеры стола.

function scrollDesktopMap(x, y, finished) {
    var rail = desktopFront.getInstanceAtDepth(4);
    var map = rail.item60;
    var width = desktopFrontWidth - 144;
    var height = desktopFrontHeight;
    var scale = desktopFrontTableScale;
    var lx = (x - rail._x - map._x - 2) * width / (map._hitWidth - 4);
    var ly = (y - map._y - 2) * 7 * height / (map._hitHeight - 4);
    var left = Math.max(0, Math.min(width - width / scale, lx - width / (2 * scale)));
    var operation = 6;
    if (finished) {
        operation = 10;
    }
    var placed = _root.submitDesktopChrome(2, [operation, Math.ceil(0 - left * scale),
        Math.floor(ly * scale - height / 2), 0]);
}
