// Copyright (c) 2026 bhgv
// EN: Change two panes during scroll and uncover their dirty regions in separate viewports.
// RU: Изменить две панели при прокрутке и открыть их участки в разных областях просмотра.

damageProbeDeadline = getTimer() + 15000; // EN/RU: Overall wait / Срок ожидания.
damageProbePanes = []; // EN/RU: Two synthetic cached panes / Две тестовые панели.


// EN: Draw one filled tile and retain its stable native key and extent.
// RU: Нарисовать заполненную плитку и задать нативный ключ и размер.
damageProbePane = function(layer, key, width, x, y) {
    var pane = layer.createEmptyMovieClip("damage" + key, key);
    pane._x = x;
    pane._y = y;
    pane._dragRasterKey = key;
    pane._dragRasterWidth = width;
    pane._dragRasterHeight = 32;
    var filled = _root.paintDesktopSVGRect(pane, 0, 0, width, 32, 13282580);
    return pane;
};


// EN: Queue a paint-only revision of pane after changing its appearance on the owner.
// RU: Поставить в очередь обновление внешнего вида панели после изменения у владельца.
damageProbeChange = function(pane) {
    pane._alpha = 50;
    desktopPresentation = desktopPresentation + 1;
    var marked = hostInput.publishFrame(desktopPresentation, true, pane._dragRasterKey, pane);
};


// EN: Publish the first camera move, then mark the two panes before it settles.
// RU: Опубликовать первый сдвиг камеры и пометить обе панели до остановки.
damageProbeFirst = function() {
    trace("IDE_DAMAGE_FIRST_VIEW");
    var shown = _root.showDesktopTable(0, 80);
    var published = _root.publishDesktopCamera();
    var first = _root.damageProbeChange(damageProbePanes[0]);
    var second = _root.damageProbeChange(damageProbePanes[1]);
    var next = setTimeout(_root.damageProbeSecond, 400);
};


// EN: Move the second pane into view while leaving the first one above it.
// RU: Перенести вторую панель в окно, оставив первую выше видимой области.
damageProbeSecond = function() {
    trace("IDE_DAMAGE_SECOND_VIEW");
    var shown = _root.showDesktopTable(0, desktopFrontHeight + 110);
    var published = _root.publishDesktopCamera();
    var next = setTimeout(_root.damageProbeBack, 400);
};


// EN: Return to the top, exposing the still-dirty part of the clipped first pane.
// RU: Вернуться к началу и открыть ещё изменённую часть обрезанной первой панели.
damageProbeBack = function() {
    trace("IDE_DAMAGE_BACK_VIEW");
    var shown = _root.showDesktopTable(0, 0);
    var published = _root.publishDesktopCamera();
    var next = setTimeout(_root.damageProbeDone, 400);
};


// EN: Ask the native fixture to check the admissions, then close the normal desktop.
// RU: Проверить допущенные нативные задачи тестом и закрыть рабочий стол штатно.
damageProbeDone = function() {
    trace("IDE_DAMAGE_DONE");
    var quit = desktopChromeCommands.push([1, 7, ""]);
};


// EN: Install source-only panes once the desktop tree is ready for its first paint.
// RU: Установить тестовые панели после готовности дерева рабочего стола.
pollDamageProbe = function() {
    if (desktopReady && !desktopOpen && desktopFront.windows.floatingCode && desktopFrontHeight > 240) {
        var dismissed = _root.dismissDesktopWelcome();
        var layer = desktopFront.windows.floatingCode;
        damageProbePanes = [_root.damageProbePane(layer, 501, 37, 120, 70),
            _root.damageProbePane(layer, 502, 53, 200, desktopFrontHeight + 200)];
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation);
        var next = setTimeout(_root.damageProbeFirst, 400);
    } else {
        if (getTimer() > damageProbeDeadline) {
            var quit = _root.damageProbeDone();
        } else {
            var again = setTimeout(_root.pollDamageProbe, 40);
        }
    }
};

var damageProbeTimer = setTimeout(_root.pollDamageProbe, 40); // EN/RU: First poll / Первый опрос.
