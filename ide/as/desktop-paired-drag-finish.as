// Copyright (c) 2026 bhgv
// EN: Commit one native window drop.
// RU: Зафиксировать перенос окна.


// EN: Release the matching native capture and publish the local MovieClip.
// RU: Завершить соответствующий нативный захват и показать локальный MovieClip.
startDesktopFloatingDrag = function(pane, x, y, inset) {
    var started = hostInput.drag(pane._dragRasterKey, x, y, inset, 0, 0);
    if (started) {
        desktopActiveDrag = [];
        desktopActiveDrag.key = pane._dragRasterKey;
        desktopActiveDrag.pane = pane;
        desktopActiveDrag.startX = Math.floor(x);
        desktopActiveDrag.startY = Math.floor(y);
    }
    return started;
};


// EN/RU: Finalize the matching native capture / Завершить текущий захват SDL.
function finishDesktopDrag(key) {
    if (desktopActiveDrag && desktopActiveDrag.key == key) {
        var drop = desktopActiveDrag;
        desktopActiveDrag = false;
        var endX = Math.floor(hostInput.get("x"));
        var endY = Math.floor(hostInput.get("y"));
        if (drop.clipCode) {
            var placed = _root.finishDesktopClipWindowDrop(drop, endX, endY);
        } else {
            if (drop.note) {
                var placed = _root.finishDesktopFloatingNoteDrop(drop, endX, endY);
            } else {
                if (drop.scenePalette) {
                    var placed = _root.finishDesktopScenePaletteDrop(drop, endX, endY);
                } else {
                    var finished = _root.finishDesktopTableDrop(drop, endX, endY);
                }
            }
        }
    }
}


// EN: Commit a native source-window gesture or apply a completed title double-click.
// RU: Зафиксировать нативный жест окна исходника либо завершённый двойной щелчок.
finishDesktopClipWindowDrop = function(drop, endX, endY) {
    var draft = drop.clipCode;
    if (!draft.closed) {
        var tap = hostInput.get("dragTravel") <= 5;
        if (tap && _root.tapDesktopFloatingTitle(draft, endX, endY)) {
            var toggled = _root.toggleDesktopClipWindow(draft);
        } else {
            if (!tap) {
                draft.titleTap = false;
            }
            var pane = drop.pane;
            var x = pane._x;
            var y = pane._y;
            var placed = _root.moveDesktopClipWindow(draft, x + (endX - drop.startX) / desktopFrontTableScale,
                y + (endY - drop.startY) / desktopFrontTableScale,
                desktopFrontWidth, desktopFrontHeight);
            if (!desktopClipFocus || desktopClipFocus.windowId != draft.windowId) {
                var focused = _root.focusDesktopClipWindow(draft, true);
            } else {
                desktopPresentation = desktopPresentation + 1;
                var published = hostInput.publishFrame(desktopPresentation, false, (pane._x - x) * desktopFrontTableScale, (pane._y - y) * desktopFrontTableScale);
            }
        }
    }
};


// EN: Commit the moved palette with a cached native tile instead of recording the full scene.
// RU: Зафиксировать палитру по кэшированной плитке без записи всей сцены.
finishDesktopScenePaletteDrop = function(drop, endX, endY) {
    var editor = drop.scenePalette;
    var pane = drop.pane;
    if (!editor.closed && editor.scenePalette) {
        var x = pane._x;
        var y = pane._y;
        var moved = _root.moveDesktopScenePalette(pane, x + (endX - drop.startX) / desktopFrontTableScale,
                y + (endY - drop.startY) / desktopFrontTableScale,
            desktopFrontWidth, desktopFrontHeight);
        editor.scenePalettePosition = [pane._x, pane._y];
        var raised = _root.raiseDesktopScenePalette(editor);
        desktopScenePalettesDirty = false;
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation, false, (pane._x - x) * desktopFrontTableScale, (pane._y - y) * desktopFrontTableScale);
    }
};


// EN: Finish a table drag, including shelf docking and the optional Dis mirror.
// RU: Завершить перенос на столе, включая стыковку с полкой и копию положения для Dis.
function finishDesktopTableDrop(drop, endX, endY) {
    if (drop.titleKey && hostInput.get("dragTravel") <= 5) {
        var tapped = _root.tapDesktopTitle(drop.titleKey, endX, endY, hostInput.get("timeMs"));
    } else {
        desktopLastTitleTap = false;
    }
    drop.sample = [endX, endY];
    drop.shelf = endX <= 79 && endY >= 0;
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
