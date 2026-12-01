// Copyright (c) 2026 bhgv
// EN: Calculate the normal origin and base width of a desktop window.
// RU: Рассчитать исходную позицию и базовую ширину окна desktop.


// EN: Return [left, top, width] in unscaled table pixels for an existing root.
// RU: Вернуть [лево, верх, ширина] корня в пикселях немасштабированного стола.
function desktopWindowGrid(key, width) {
    var left = 96;
    var group = key - 13;
    if (!(key - 28)) {
        group = 7;
    }
    var top = 72 + group * 320;
    var wide = Math.max(96, width - 216);
    if (!(Math.min(key, 8) - key)) {
        var columns = 1 + !(Math.max(width, 900) - width);
        var row = Math.floor((key - 1) / columns);
        wide = Math.max(24, Math.floor((width - 216) / columns));
        left = 96 + (key - 1 - row * columns) * (wide + 16);
        top = 72 + row * 288;
    }
    return [left, top, wide];
}
