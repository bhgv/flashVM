// Copyright (c) 2026 bhgv
// EN: Supply real SDL hits using the displayed source windows and shelf.
// RU: Задавать точки SDL по показанным редакторам исходника и левой полке.

windowFixtureSent = 0; // EN/RU: Last SDL command / последняя команда SDL.
windowFixtureStep = 0 - 2; // EN/RU: Last verified stage / последний проверенный этап.
windowFixtureTurns = 0; // EN/RU: Watchdog counter / предел ожидания.
windowFixtureStock = onTerminalEvent; // EN/RU: Normal application dispatcher / штатный обработчик IDE.


// EN: Publish a command or result through the real workspace namespace.
// RU: Передать команду или результат через штатное пространство имён.
asinc function writeWindowFixture(path, content) {
    var file = vfs.open(path, "wx");
    var bytes = [];
    var at = 0;
    while (Math.max(0, content.length - at)) {
        var copied = bytes.push(content.charCodeAt(at));
        at = at + 1;
    }
    var sent = file.write(bytes);
    var closed = file.close();
    return sent;
}


// EN: Record a contact at native screen coordinates, with optional displacement.
// RU: Записать контакт в экранных координатах с возможным смещением.
sendWindowFixture = function(kind, clip, x, y, dx, dy) {
    var point = [];
    point.x = x;
    point.y = y;
    var mapped = clip.localToGlobal(point);
    var left = Math.round(point.x);
    var top = Math.round(point.y);
    windowFixtureSent = windowFixtureSent + 1;
    var command = kind + " " + left + " " + top + " " + (left + dx) + " " + (top + dy) + "\n";
    var saved = _root.writeWindowFixture("window-step-" + windowFixtureSent + ".txt", command);
};


// EN: Wait for the vertical and horizontal thumbs to move without a caret edit.
// RU: Дождаться прокрутки обеих полос без перемещения курсора.
observeWindowFixtureScroll = function(editor, step) {
    var pane = editor.pane;
    var body = pane.body;
    if (!(step + 2) * !!pane.sourceScrollbars * !!editor.sourceVertical[1] * !!editor.sourceHorizontal[1]) {
        windowFixtureStart = [pane._x, pane._y, editor.frame[7], body.hscroll];
        windowFixtureStep = 0 - 1;
        var sent = _root.sendWindowFixture(4, pane, body._x + 116, body._y + 90, 0 - 70, 0 - 72);
    }
    if (!(step + 1) * Math.max(0, editor.frame[7] - windowFixtureStart[2]) *
        Math.max(0, body.hscroll - windowFixtureStart[3])) {
        windowFixtureAfterDrag = [editor.frame[7], body.hscroll];
        windowFixtureStep = 0 - 3;
        var sent = _root.sendWindowFixture(5, pane, body._x + 116, body._y + 74, 90, 91);
    }
    if (!(step + 3) * Math.max(0, windowFixtureAfterDrag[0] - editor.frame[7]) *
        Math.max(0, windowFixtureAfterDrag[1] - body.hscroll) *
        !(pane._x - windowFixtureStart[0]) * !(pane._y - windowFixtureStart[1])) {
        windowFixtureStep = 0;
    }
    if (!step * !!pane.sourceScrollbars * !!editor.sourceVertical[1] * !!editor.sourceHorizontal[1]) {
        windowFixtureCaret = editor.frame[5][4];
        windowFixtureWidth = pane._hitWidth;
        windowFixtureHeight = pane._hitHeight;
        var rail = desktopFront.getInstanceAtDepth(3);
        windowFixtureCard = rail.item20._hitHeight;
        windowFixtureNextCard = rail.item21._desktopShelfY;
        windowFixtureStep = 1;
        var sent = _root.sendWindowFixture(1, pane, body._x + body._width + 4, body._y + 6, 0, 65);
    }
    if (!(step - 1) * Math.max(0, editor.frame[7] - 4)) {
        windowFixtureStep = 2;
        var sent = _root.sendWindowFixture(1, pane, body._x + 6, body._y + body._height + 4, 65, 0);
    }
    if (!(step - 2) * Math.max(0, body.hscroll) * !(editor.frame[5][4] - windowFixtureCaret)) {
        windowFixtureStep = 3;
        var sent = _root.sendWindowFixture(1, pane, pane._hitWidth - 3, pane._hitHeight - 3, 45, 80);
    }
};
