// Copyright (c) 2026 bhgv
// EN: Invalidate the local FlashVM raster while keeping the Dis ticket.
// RU: Обновить локальный растр FlashVM с сохранением билета Dis.


// EN: Publish a paint-only revision of the captured pane. When a stroke is
// still growing, first and last bound the changed pixels in stage coordinates.
// sweep optionally supplies one native circular pass in stage coordinates.
// RU: Опубликовать ревизию отрисовки захваченной панели. Пока мазок растёт,
// first и last ограничивают изменения в координатах сцены, а хост может
// показать промежуточную ревизию панели. sweep может задавать один проход
// круглой кисти в координатах сцены.
function publishDesktopInk(pane, growing, first, last, sweep) {
    var key = pane._dragRasterKey;
    desktopPresentation = desktopPresentation + 1;
    if (key && growing) {
        var rect = [Math.floor(first.x) - 2, Math.floor(first.y) - 2,
            Math.ceil(last.x) + 2, Math.ceil(last.y) + 2];
        if (sweep) {
            rect.sweep = sweep;
        }
        desktopInkPublished = hostInput.publishFrame(desktopPresentation, true, key, pane, rect);
    } else {
        if (key) {
            desktopInkPublished = hostInput.publishFrame(desktopPresentation, true, key, pane);
        } else {
            desktopInkPublished = hostInput.publishFrame(desktopPresentation, true);
        }
    }
}
