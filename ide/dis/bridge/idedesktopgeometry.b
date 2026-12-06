# Copyright (c) 2026 bhgv
# EN: Convert paired window size proposals to authoritative table geometry.
# RU: Преобразовывать предложения размеров окон в геометрию стола.


# EN: Map a visible root key to the shared stack namespace, or -1.
# RU: Сопоставить ключ корня с ячейкой общего порядка либо вернуть -1.
rootindex(key: int): int
{
    if (key >= 1 && key <= MaxWindows) {
        return key - 1;
    }
    if (key >= 13 && key <= 19) {
        return MaxWindows + key - 13;
    }
    if (key == 28) {
        return 2 * MaxWindows - 1;
    }
    return -1;
}


# EN: Set the maximized rectangle in table pixels at the current camera.
# Keep the ordinary geometry for restore and the current stack membership.
# RU: Развернуть окно в видимой области стола. Сохранить обычную геометрию
# для восстановления и принадлежность общему порядку окон.
maximizeintable(window: ref Window, width, height, pan, scroll, zoom, desired: int)
{
    window.maximized = desired;
    window.tablemax = desired;
    if (desired) {
        window.maxleft = 84 - pan * 100 / zoom;
        window.maxtop = 48 + scroll * 100 / zoom;
        window.maxwide = (width - tools->RightWidth - 92) * 100 / zoom;
        window.maxhigh = (height - 60) * 100 / zoom;
    }
}


# EN: Commit an absolute table-root rectangle after a border drag.
# RU: Применить абсолютный прямоугольник корня после переноса границы.
resizewindow(window: ref Window, index, width, left, top, wide, high: int)
{
    if (window.root != 0) {
        index = window.root - 1;
    }
    (gridx, gridy, unusedwidth, unusedheight) := geometry(index, width);
    if (window.root != 0) {
        gridx = 96;
        gridy = 72 + index * 320;
    }
    window.maximized = 0;
    window.tablemax = 0;
    window.zoom = 100;
    window.manualwide = wide;
    window.manualhigh = high;
    move(window, left - gridx, top - gridy);
}


# EN: Add window state bits to ItemView without affecting its color/style flags.
# RU: Добавить признаки окна в ItemView, сохраняя младшие биты оформления.
windowstyle(window: ref Window): int
{
    style := 0;
    if (window.maximized && window.tablemax) {
        style += StyleTableMax;
    }
    if (window.manualwide > 0) {
        style += StyleManualSize;
    }
    return style;
}
