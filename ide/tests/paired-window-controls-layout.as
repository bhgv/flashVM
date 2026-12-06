// Copyright (c) 2026 bhgv
// EN: Check committed resizing, proportional shelf geometry and maximize stacking.
// RU: Проверить размеры окон, пропорции полки и порядок развёрнутого окна.


// EN: Check the bottom/right resize and the stationary opposite edges.
// RU: Проверить перенос правой и нижней границ и неподвижность противоположных.
observeWindowFixtureSize = function(editor, step) {
    var pane = editor.pane;
    var table = _root.desktopLayer(desktopFront, 2);
    var shelf = desktopFront.getInstanceAtDepth(3);
    if (!(step - 3) * pane._desktopSized * !(pane._hitWidth - windowFixtureWidth - 45) *
        !(pane._hitHeight - windowFixtureHeight - 80) * Math.max(0, shelf.item20._hitHeight - windowFixtureCard) *
        !(shelf.item20._hitWidth - 68) *
        !(shelf.item21._desktopShelfY - windowFixtureNextCard - shelf.item20._hitHeight + windowFixtureCard)) {
        windowFixtureStep = 4;
        windowFixtureRight = pane._x + pane._hitWidth;
        windowFixtureBottom = pane._y + pane._hitHeight;
        var sent = _root.sendWindowFixture(1, pane, 3, 3, 0 - 20, 0 - 14);
    }
    if (!(step - 4) * !(pane._hitWidth - windowFixtureWidth - 65) *
        !(pane._hitHeight - windowFixtureHeight - 94) * !(pane._x + pane._hitWidth - windowFixtureRight) *
        !(pane._y + pane._hitHeight - windowFixtureBottom) * !(pane._parent.getDepth() - table.getDepth())) {
        windowFixtureStep = 5;
        var sent = _root.sendWindowFixture(2, pane, 35, 12, 0, 0);
    }
};


// EN: Reveal a sibling above the maximized pane, then pan both with the desktop.
// RU: Поднять соседнее окно поверх развёрнутого, затем прокрутить оба вместе со столом.
observeWindowFixtureStack = function(editor, step) {
    var pane = editor.pane;
    var table = _root.desktopLayer(desktopFront, 2);
    var shelf = desktopFront.getInstanceAtDepth(3);
    var console = table.item2;
    if (!(step - 5) * pane._desktopMaximized * !desktopMaximizeFlight * !desktopMaximizePending[1] *
        Math.max(0, pane._hitWidth - windowFixtureWidth - 80) * !!console) {
        windowFixtureStep = 6;
        var sent = _root.sendWindowFixture(3, shelf.item21, 20, 10, 0, 0);
    }
    if (!(step - 6) * pane._desktopMaximized * Math.max(0, console.getDepth() - pane.getDepth())) {
        windowFixtureStep = 7;
        windowFixtureTableY = table._y;
        var sent = _root.sendWindowFixture(4, desktopFront, 700, 55, 0, 0 - 48);
    }
    if (!(step - 7) * pane._desktopMaximized * Math.max(0, windowFixtureTableY - table._y)) {
        var done = _root.finishWindowFixture("PASS middle and touch content pan, scrollbars, borders, shelf and stacking");
    }
};


// EN: Publish the result before the SDL fixture closes the application.
// RU: Записать результат перед завершением приложения через SDL.
finishWindowFixture = function(message) {
    windowFixtureStep = 99;
    var saved = _root.writeWindowFixture("window-proof.txt", message);

};


// EN: Run the observer after the stock owner, yielding while it waits on input.
// RU: Проверять после штатного владельца, уступая ему при ожидании ввода.
onTerminalEvent = function() {
    var delay = _root.windowFixtureStock();
    var editor = desktopEditors[1];
    if (!!editor.frame * desktopReady * !desktopOutgoing * !editor.pending) {
        var step = windowFixtureStep;
        if (Math.max(0, 3 - step)) {
            var checked = _root.observeWindowFixtureScroll(editor, step);
        } else {
            if (Math.max(0, 5 - step)) {
                var checked = _root.observeWindowFixtureSize(editor, step);
            } else {
                if (Math.max(0, 8 - step)) {
                    var checked = _root.observeWindowFixtureStack(editor, step);
                }
            }
        }
    }
    if (Math.max(0, 98 - windowFixtureStep)) {
        windowFixtureTurns = windowFixtureTurns + 1;
        delay = 15;
        if (Math.max(0, windowFixtureTurns - 1200)) {
            var timed = _root.finishWindowFixture("FAIL stage " + windowFixtureStep + " frame=" + !!editor.frame +
                " text=" + editor.frame[2].length + " rows=" + editor.rows + " v=" + editor.sourceVertical[1] +
                " h=" + editor.sourceHorizontal[1] + " total=" + editor.frame[5][6] + " w=" + editor.pane.body._width + " clip=" + !!editor.pane.sourceScrollbars +
                " size=" + editor.pane._hitWidth + "x" + editor.pane._hitHeight +
                " offset=" + editor.pane.body.hscroll + "," + editor.frame[7]);
        }
    }
    return delay;
};
