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
