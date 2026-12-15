// Copyright (c) 2026 bhgv
// EN: Drive the right-shelf debugger, scene tabs, camera and visible breakpoint commands.
// RU: Проверить отладку с правой полки, вкладки сцены, камеру и видимые точки останова.

sessionStep = 0; // EN/RU: Last command / последняя команда.
sessionDeadline = getTimer() + 30000; // EN/RU: Bound the coupled check / предел парной проверки.


// EN: Compute the position of a copied pane in the displayed desktop.
// RU: Получить положение панели в показанном рабочем столе.
debugSessionPosition = function(pane) {
    var xy = [];
    xy.x = 0;
    xy.y = 0;
    var converted = pane.localToGlobal(xy);
    return xy;
};


// EN: Use the visible Movie tab and preserve each active debug window and the exact stop.
// RU: Нажать видимую вкладку Movie и сохранить каждое окно отладки и номер остановки.
debugSessionSelectMovie = function(editor) {
    var button = editor.scenePalette.controls.getInstanceAtDepth(4);
    var point = [];
    point.x = 4;
    point.y = 5;
    var converted = button.localToGlobal(point);
    var hit = _root.desktopSVGSceneHit(editor, point.x, point.y);
    if (hit == 4) {
        trace("PASS Debug Start opened the unaccepted AS2 source, Watch and Output on both rails");
        sessionGuest = editor.sceneMovie;
        sessionWindow = editor.movieWindow;
        sessionWatch = editor.movieWatch.window;
        sessionSource = editor.movieSource;
        sessionStop = sessionGuest.debugStop;
        sessionStep = 2;
        var pressed = _root.pressDesktopSVGScene(editor, hit);
    }
};


// EN: Move the displayed workspace and return to the editor while the same guest remains paused.
// RU: Сдвинуть рабочий стол и вернуться к редактору, пока тот же гость остаётся на остановке.
debugSessionCamera = function(editor, step) {
    if (step == 2 && editor.sceneTab == 4 && editor.sceneMovie == sessionGuest &&
        editor.movieWindow == sessionWindow && editor.movieWatch.window == sessionWatch &&
        editor.movieSource == sessionSource && !sessionWindow.closed && !sessionWatch.closed) {
        trace("PASS Scene Movie kept the right-shelf debug session and its windows");
        sessionPan = desktopLocalPan;
        sessionScroll = desktopLocalScroll;
        sessionOrigin = _root.debugSessionPosition(editor.pane);
        sessionStep = 3;
        var moved = _root.applyDesktopChromeState(2, [0, sessionPan + 17, sessionScroll + 53, 0, 0, 0, 0, 1]);
    }
    if (step == 3 && !desktopViewportPending && !desktopViewportFlight) {
        var at = _root.debugSessionPosition(editor.pane);
        if (at.x == sessionOrigin.x + 17 && at.y == sessionOrigin.y - 53) {
            sessionStep = 4;
            var moved = _root.applyDesktopChromeState(2, [0, sessionPan, sessionScroll, 0, 0, 0, 0, 1]);
        }
    }
    if (step == 4 && !desktopViewportPending && !desktopViewportFlight) {
        var at = _root.debugSessionPosition(editor.pane);
        if (at.x == sessionOrigin.x && at.y == sessionOrigin.y && sessionGuest.debugStop == sessionStop &&
            editor.movieSource == sessionSource && sessionSource.frame && !sessionSource.closed) {
            trace("PASS paused debugger and editor returned with the desktop viewport");
            sessionStep = 5;
            var pending = _root.debugSessionGutter(sessionSource, 2);
        }
    }
};


// EN: Hit a rendered movie button through normal toolbar coordinate mapping.
// RU: Вызвать показанную кнопку ролика с обычным преобразованием её координат.
debugSessionButton = function(note, number) {
    var button = note.pane.getInstanceAtDepth(number);
    var point = [];
    point.x = 5;
    point.y = 5;
    var converted = button.localToGlobal(point);
    var hit = _root.desktopMovieToolbarHit(note, point.x, point.y);
    if (hit == number) {
        var sent = _root.pressDesktopFloatingNote(note, point.x, point.y, 2, 1);
    }
};


// EN: Press the displayed gutter at the pixel row that maps to the requested source line.
// RU: Нажать на поле точек в строке, которая соответствует номеру в исходнике.
debugSessionGutter = function(source, line) {
    var pane = source.pane;
    var gutter = pane.lineNumbers;
    var offset = 2;
    var hit = false;
    while (!hit && offset < gutter.textHeight) {
        var point = [];
        point.x = gutter._x + gutter._width - 3;
        point.y = gutter._y + offset;
        var mapped = pane.localToGlobal(point);
        if (_root.desktopDebugHitLine(source, point.x, point.y) == line) {
            hit = _root.routeDesktopDebugSourcePress(source, 2, 1, 2, point.x, point.y);
        }
        offset = offset + 2;
    }
    return hit;
};


// EN: Check both acknowledgements, then continue to a real breakpoint and step away.
// RU: Проверить оба подтверждения, затем продолжить до реальной точки и выполнить шаг.
debugSessionPoints = function(editor, step) {
    var marks = _root.desktopMoviePointLines(sessionSource);
    var idle = !editor.moviePointQueue.length && !editor.moviePointPending;
    var marker = sessionSource.pane.breakpointMarks.text;
    if (step == 5 && idle && !marks.l2 && sessionGuest.debugPointAck == 1 && sessionGuest.debugPointStatus) {
        if (marker.indexOf("○") < 0 && sessionSource.message.indexOf("Line 2 has no executable ActionScript") == 0) {
            trace("PASS rejected empty line cleared the pending breakpoint");
            sessionStep = 6;
            var placed = _root.debugSessionGutter(sessionSource, 3);
        }
    }
    if (step == 6 && idle && marks.l3 == 2 && marker.indexOf("●") >= 0) {
        sessionStep = 7;
        var cleared = _root.debugSessionGutter(sessionSource, 3);
    }
    if (step == 7 && idle && !marks.l3 && sessionGuest.debugPointAck >= 3 && !sessionGuest.debugPointStatus &&
        marker.indexOf("●") < 0) {
        trace("PASS debug gutter acknowledged set and clear");
        sessionStep = 8;
        var queued = _root.debugSessionGutter(sessionSource, 3);
    }
    if (step == 8 && idle && marks.l3 == 2) {
        sessionStep = 9;
        var continued = _root.debugSessionButton(sessionWindow, 11);
    }
    if (step == 9 && sessionGuest.debugStop && sessionGuest.debugStop != sessionStop && sessionGuest.debugLine == 3) {
        trace("PASS Debug Movie Continue stopped at the requested line");
        sessionStop = sessionGuest.debugStop;
        sessionStep = 10;
        var stepped = _root.debugSessionButton(sessionWindow, 12);
    }
    if (step == 10 && sessionGuest.debugStop && sessionGuest.debugStop != sessionStop &&
        editor.movieNote.text.indexOf("DEBUG TURN ") >= 0) {
        trace("PASS Debug Movie Step reached a new action");
        sessionStep = 11;
    }
};


// EN: Poll the published toolbar, viewport and guest replies until completion.
// RU: Опросить показанную панель, положение стола и ответы гостя до завершения.
pollPairedMovieDebugSession = function() {
    var editor = desktopSVG[1];
    var step = sessionStep;
    if (step <= 1) {
        var started = _root.startPairedMovieDebugSession(editor, step);
    }
    if (step >= 2 && step < 5) {
        var moved = _root.debugSessionCamera(editor, step);
    }
    if (step >= 5 && step < 11) {
        var updated = _root.debugSessionPoints(editor, step);
    }
    if (sessionStep < 11 && getTimer() < sessionDeadline) {
        var timer = setTimeout(_root.pollPairedMovieDebugSession, 20);
    } else {
        if (sessionStep != 11) {
            trace("FAIL shelf debug session step " + sessionStep + " · " + editor.sceneNotice);
            trace("stop=" + sessionGuest.debugStop + " line=" + sessionGuest.debugLine +
                " ack=" + sessionGuest.debugPointAck + " pending=" + !!editor.moviePointPending);
        }
        var stopped = _root.stopDesktopSVGTest(editor);
        // EN: Discard the private test draft before asking the desktop to quit.
        // RU: Сбросить тестовый черновик перед запросом завершения рабочего стола.
        var draft = editor.clipDrafts[1];
        if (draft && !draft.closed) {
            var discarded = _root.closeDesktopClipWindow(draft);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};

debugSessionTimer = setTimeout(_root.pollPairedMovieDebugSession, 20); // EN/RU: First owner-loop probe / первый опрос владельца.
