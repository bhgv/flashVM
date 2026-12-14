// Copyright (c) 2026 bhgv
// EN: Observe a scripted shelf Test while the SVG window shares the desktop table.
// RU: Проверить запуск скрипта с полки при развёрнутом SVG-окне на общем столе.

movieTestStage = 0; // EN/RU: Last requested UI step / последняя команда интерфейса.
movieTestAdvance = _root.advanceDesktopSVGTest; // EN/RU: Production tick route / штатный такт Test.
movieTestDeadline = getTimer() + 18000; // EN/RU: Bound the paired check / предел ожидания проверки.


// EN: Check the first tick request returns before any guest frame is published.
// RU: Проверить, что запрос первого такта возвращается до публикации кадра.
advanceDesktopSVGTest = function(editor) {
    var awaiting = !!editor.sceneMovie * !editor.sceneMovie.frame;
    var next = _root.movieTestAdvance(editor);
    if (awaiting && !editor.sceneMovie.frame && !editor.sceneMovie.image) {
        if (!movieTestDeferred) {
            trace("PASS shelf Test returned before publishing the first guest frame");
            movieTestDeferred = true;
        }
    }
};


// EN: Return pane's top-left corner in physical viewport coordinates.
// RU: Вернуть левый верхний угол pane в координатах видимой области.
movieTestPosition = function(pane) {
    var point = [];
    point.x = 0;
    point.y = 0;
    var mapped = pane.localToGlobal(point);
    return point;
};


// EN: Verify the preview has room for its film, including with a maximized editor.
// RU: Проверить, что окно просмотра с фильмом помещается при развёрнутом редакторе.
movieTestVisible = function(window) {
    var pane = window.pane;
    var start = _root.movieTestPosition(pane);
    var end = [];
    end.x = pane._hitWidth;
    end.y = pane._hitHeight;
    var mapped = pane.localToGlobal(end);
    return start.x >= 0 && start.y >= 0 && end.x <= desktopFrontWidth && end.y <= desktopFrontHeight;
};


// EN: Use shelf commands and the native chrome reply route, waiting for each committed view.
// RU: Использовать команды полки и маршрут ответа хрома, ожидая каждый принятый снимок.
pollPairedMaximizedMovieTest = function() {
    var editor = desktopSVG[1];
    var pane = _root.desktopRootWindow(1);
    var step = movieTestStage;
    if (desktopReady && pane && editor.frame && !editor.pending && !editor.queue.length) {
        if (!step) {
            var focused = _root.focusDesktopSVG(editor, false);
            movieTestStage = 1;
            var maximized = _root.dispatchDesktopChromeCommand(1, 11);
        }
        if (step == 1 && pane._desktopMaximized && !desktopMaximizePending[1]) {
            var top = _root.movieTestPosition(pane);
            if (Math.abs(top.y) <= 1) {
                trace("PASS maximized SVG reaches the top of the desktop after layout acknowledgement");
            } else {
                trace("FAIL maximized SVG left a gap of " + top.y + " pixels");
            }
            // EN/RU: Exercise a sparse floating layer / проверить разреженный слой окон.
            if (editor.scenePalette) {
                var raised = editor.scenePalette.swapDepths(900000);
            }
            movieTestStage = 2;
            var tested = _root.dispatchDesktopChromeCommand(1, 62);
        }
        if (step == 2 && editor.movieWindow.layoutWorker.task &&
            !editor.movieWindow.layoutWorker.pending &&
            editor.sceneMovie.image && editor.sceneTrace &&
            editor.sceneTrace.indexOf("MAXIMIZED SCENE SCRIPT") >= 0 && _root.movieTestVisible(editor.movieWindow)) {
            trace("PASS shelf Test displayed the scripted movie inside the visible desktop");
            movieTestOrigin = _root.movieTestPosition(pane);
            var pan = desktopLocalPan + 17;
            var scroll = desktopLocalScroll + 53;
            movieTestStage = 3;
            var moved = _root.applyDesktopChromeState(2, [0, pan, scroll, 0, 0, 0, 0, 1]);
        }
        if (step == 3 && !desktopViewportPending && !desktopViewportFlight) {
            var position = _root.movieTestPosition(pane);
            if (pane._parent == _root.desktopLayer(desktopFront, 2) && pane._desktopMaximized &&
                position.x == movieTestOrigin.x + 17 && position.y == movieTestOrigin.y - 53) {
                trace("PASS maximized SVG moved with the committed desktop pan and scroll during Test");
                movieTestStage = 4;
                var output = _root.showDesktopSVGTestOutput(editor);
            }
        }
        if (step == 4 && !editor.movieNote.layoutWorker.pending && editor.movieWindow.layoutWorker.task &&
            editor.movieNote.layoutWorker.task && editor.movieWindow.layoutWorker.task != editor.movieNote.layoutWorker.task) {
            var closed = _root.closeDesktopFloatingNote(editor.movieNote);
            if (editor.movieWindow.layoutWorker.task && editor.sceneTesting) {
                trace("PASS Test and its output used distinct window workers");
                movieTestStage = 5;
            }
        }
    }
    if (movieTestStage < 5 && getTimer() < movieTestDeadline) {
        var next = setTimeout(_root.pollPairedMaximizedMovieTest, 30);
    } else {
        var stopped = _root.stopDesktopSVGTest(editor);
        if (movieTestStage != 5) {
            trace("FAIL maximized shelf Test step " + movieTestStage + " " + editor.movieOutput);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};

movieTestTimer = setTimeout(_root.pollPairedMaximizedMovieTest, 30); // EN/RU: First probe / первый опрос.
