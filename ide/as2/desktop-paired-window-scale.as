// Copyright (c) 2026 bhgv
// EN: Apply a local window zoom to its MovieClip subtree.
// RU: Применить местный масштаб окна ко всему поддереву MovieClip.


// EN: Base the transform on authored geometry, even after rapid successive zooms.
// RU: Считать преобразование от исходной геометрии и при быстрой серии изменений.
function scaleDesktopWindow(pane, zoom, width) {
    var base = _root.desktopWindowGrid(pane._dragRasterKey, width);
    var wide = Math.floor(base[2] * zoom / 100);
    var high = Math.floor(252 * zoom / 100);
    pane._xscale = 100 * wide / pane._hitWidth;
    pane._yscale = 100 * high / pane._hitHeight;
    pane._desktopWindowZoom = zoom;
}
