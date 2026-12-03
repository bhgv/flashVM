// Copyright (c) 2026 bhgv
// EN: Commit one native window drop.
// RU: Зафиксировать перенос окна.


// EN: Release the matching native capture and publish the local MovieClip.
// RU: Завершить соответствующий нативный захват и показать локальный MovieClip.
function finishDesktopDrag(key) {
    if (!(!desktopActiveDrag) * !(desktopActiveDrag.key - key)) {
        var drop = desktopActiveDrag;
        desktopActiveDrag = false;
        var endX = Math.floor(hostInput.get("x"));
        var endY = Math.floor(hostInput.get("y"));
        if (drop.titleKey * !Math.max(0, hostInput.get("dragTravel") - 5)) {
            var tapped = _root.tapDesktopTitle(drop.titleKey, endX, endY, hostInput.get("timeMs"));
        } else {
            desktopLastTitleTap = false;
        }
        drop.sample = [endX, endY];
        drop.shelf = !(Math.min(endX, 79) - endX) * !(Math.max(endY, 48) - endY);
        var placed = _root.placeDesktopDrop(drop.pane, drop);
        drop.x = drop.pane._x;
        drop.y = drop.pane._y;
        drop.hidden = drop.shelf * 1;
        drop.zoom = 0;
        if (drop.pane._desktopWindowZoom) {
            drop.zoom = drop.pane._desktopWindowZoom;
        }
        drop.pane = false;
        var recorded = _root.recordDesktopPlacement(drop);
        desktopPresentation = desktopPresentation + 1;
        if (desktopScenePalettesDirty) {
            desktopScenePalettesDirty = false;
            var published = hostInput.publishFrame(desktopPresentation);
        } else {
            var published = hostInput.publishFrame(desktopPresentation, false, drop.shiftX, drop.shiftY);
        }
    }
}
