// Copyright (c) 2026 bhgv
// EN: Group overview repaints during a rapid sequence of local placements.
// RU: Объединить перерисовки карты при серии локальных переносов.


// EN: Schedule one local repaint. The main pane is already visible at its new position.
// RU: Запланировать одну локальную перерисовку. Панель уже видна в новом положении.
function scheduleDesktopAtlas() {
    if (desktopAtlasTimer) {
        var cancelled = clearTimeout(desktopAtlasTimer);
    }
    desktopAtlasDue = false;
    var ready = function() {
        desktopAtlasTimer = 0;
        desktopAtlasDue = true;
    };
    desktopAtlasTimer = setTimeout(ready, 80);
}
