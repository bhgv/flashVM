// Copyright (c) 2026 bhgv
// EN: Bound movable window roots to the responsive table and its seven pages.
// RU: Ограничить положение подвижных окон сеткой стола и его семью страницами.


// EN: Return table-local coordinates that preserve a reachable header.
// RU: Вернуть координаты стола, сохраняющие доступ к заголовку.
function desktopWindowPosition(pane, x, y) {
    var width = desktopFrontWidth;
    var base = _root.desktopWindowGrid(pane._dragRasterKey, width);
    var baseX = base[0];
    var baseY = base[1];
    var maxX = Math.min(width - 128, baseX + 2048);
    var bottom = Math.max(0, 7 * desktopFrontHeight - pane._hitHeight * pane._yscale / 100);
    var maxY = Math.floor(Math.min(bottom, baseY + 2600));
    return [Math.max(baseX - 2048, Math.min(maxX, x)),
        Math.max(0, Math.min(maxY, Math.max(baseY - 2600, y)))];
}
