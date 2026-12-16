// Copyright (c) 2026 bhgv
// EN: Coalesce remote camera receipts independently of local wheel and drag paint.
// RU: Объединять отчёты о камере независимо от отрисовки колеса и перетаскивания.


// EN: Restart a short monotonic deadline. The visible transform was already
// applied. A workspace action can consume the pending camera before this timer.
// RU: Перезапустить короткий таймер. Видимое преобразование уже применено.
// Команда рабочего пространства может забрать камеру до истечения таймера.
scheduleDesktopViewport = function() {
    if (desktopViewportTimer) {
        var removed = clearTimeout(desktopViewportTimer);
    }
    desktopViewportDue = false;
    desktopViewportTimer = setTimeout(function() {
        desktopViewportTimer = 0;
        desktopViewportDue = desktopViewportPending;
    }, 90);
};


// EN: Present a translated viewport, then adopt its cached placement once movement stops.
// RU: Показать сдвинутый вид и принять готовую раскладку после остановки.
publishDesktopCamera = function() {
    desktopPresentation = desktopPresentation + 1;
    if (!hostInput.publishCamera) {
        var painted = hostInput.publishFrame(desktopPresentation, true);
    } else {
        var outline = desktopFront.getInstanceAtDepth(4).item62;
        var published = hostInput.publishCamera(desktopPresentation, desktopFrontTableX, desktopFrontTableY, outline);
        var scheduled = _root.scheduleDesktopCameraPaintEnd();
    }
};


// EN: Keep an active camera until the last wheel sample, including at a clamped edge.
// RU: Удерживать активную камеру до последнего шага колеса, включая упор в границу.
scheduleDesktopCameraPaintEnd = function() {
    if (desktopCameraPaintTimer) {
        var removed = clearTimeout(desktopCameraPaintTimer);
    }
    desktopCameraPaintTimer = setTimeout(function() {
        desktopCameraPaintTimer = 0;
        desktopPresentation = desktopPresentation + 1;
        if (hostInput.finishCamera) {
            var painted = hostInput.finishCamera(desktopPresentation);
        } else {
            var painted = hostInput.publishFrame(desktopPresentation);
        }
    }, 90);
};
