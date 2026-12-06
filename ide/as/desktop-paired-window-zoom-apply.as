// Copyright (c) 2026 bhgv
// EN: Commit a window-scale change before publishing it to the other VM.
// RU: Применить изменение масштаба окна до его передачи другой VM.


// EN: Change the local subtree, then publish copied state to the pane's worker.
// RU: Изменить локальное поддерево, затем передать состояние потоку панели.
function zoomDesktopWindow(pane, step) {
    if (pane._desktopSized) {
        var ratio = 1 + step / 100;
        var wide = Math.max(220, Math.min(2048, Math.round(pane._hitWidth * ratio)));
        var high = Math.max(140, Math.min(2048, Math.round(pane._hitHeight * ratio)));
        var applied = _root.applyDesktopWindowSize(pane, [pane._x, pane._y, wide, high]);
    } else {
        var zoomed = _root.zoomDesktopGridWindow(pane, step);
    }
}


// EN: Preview zoom of a grid-sized window and mirror the retained grid scale.
// RU: Показать масштаб окна сетки и передать его сохранённый коэффициент.
function zoomDesktopGridWindow(pane, step) {
    var width = desktopFrontWidth;
    var zoom = pane._desktopWindowZoom;
    if (!zoom) {
        var base = _root.desktopWindowGrid(pane._dragRasterKey, width);
        zoom = Math.round(pane._hitWidth * 10 / base[2]) * 10;
    }
    var next = Math.max(50, Math.min(180, zoom + step));
    if (next - zoom) {
        var scaled = _root.scaleDesktopWindow(pane, next, width);
        var position = _root.desktopWindowPosition(pane, pane._x, pane._y);
        pane._x = position[0];
        pane._y = position[1];
        var raised = _root.raiseDesktopWindow(pane, false);
        var place = [];
        place.key = pane._dragRasterKey;
        place.x = pane._x;
        place.y = pane._y;
        place.focus = place.key;
        place.hidden = 0;
        place.zoom = next;
        var recorded = _root.recordDesktopPlacement(place);
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation);
    }
}
