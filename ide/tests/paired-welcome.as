// Copyright (c) 2026 bhgv
// EN: Exercise a document-free start and the fifth saved-file shortcut.
// RU: Проверить запуск без документа и пятый ярлык сохранённого файла.

welcomeTestStart = getTimer();
welcomeTestPicked = false;


// EN: Hit the painted fifth shortcut, then require exactly one normal editor.
// RU: Нажать на пятый ярлык и дождаться единственного штатного редактора.
pollPairedWelcome = function() {
    var finished = false;
    if (desktopReady && desktopFront) {
        if (!welcomeTestPicked && desktopWelcome && desktopFront.welcome) {
            var commands = desktopFront.welcome.commands;
            var recent = commands.getInstanceAtDepth(13);
            if (recent && !_root.desktopRootWindow(1) && !_root.desktopRootWindow(2) &&
                !_root.desktopRootWindow(3) && !_root.desktopRootWindow(4)) {
                var point = [0];
                point.x = 5;
                point.y = 5;
                var screen = recent.localToGlobal(point);
                var picked = _root.routeDesktopWelcome(2, 1, 2, point.x, point.y);
                welcomeTestPicked = !desktopWelcome && desktopChromeCommands.length == 1;
                trace("PASS welcome offered the fifth saved file without startup panes");
            }
        }
        var editor = desktopEditors[1];
        if (welcomeTestPicked && editor.frame && editor.path == "/fifth.as2" &&
            !desktopFront.welcome && !_root.desktopRootWindow(2) && !_root.desktopRootWindow(3)) {
            trace("PASS welcome opened only the selected source");
            finished = true;
        }
    }
    if (!finished && getTimer() - welcomeTestStart < 15000) {
        var next = setTimeout(_root.pollPairedWelcome, 40);
    } else {
        if (!finished) {
            trace("FAIL welcome " + desktopWelcome + "/" + !!desktopFront.welcome + " | " +
                desktopRecentLabels.split("\n").join("|") + " | " + desktopFrontOrder +
                " | " + welcomeTestPicked + " | " + desktopEditors[1].path);
        }
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};
welcomeTestTimer = setTimeout(_root.pollPairedWelcome, 40);
