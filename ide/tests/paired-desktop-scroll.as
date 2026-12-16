// Copyright (c) 2026 bhgv
// EN: Verify that native overscroll does no camera work until the wheel reverses.
// RU: Проверить, что прокрутка за границей не обновляет камеру до смены направления.

scrollPhase = 0; // Observer phase.
scrollDeadline = getTimer() + 25000; // Bound the integration run.
scrollSent = 0; // Worker requests before the synthetic wheel burst.
scrollDeferred = 0; // Revision of the requested repaint during the camera move.


// EN: Submit an ordinary repaint while the camera owns the raster.
// RU: Запросить обычную перерисовку, пока растер занят сдвигом камеры.
checkDesktopWheelDeferral = function() {
    var camera = _root.publishDesktopCamera();
    var before = hostInput.get("frameRevision");
    desktopPresentation = desktopPresentation + 1;
    scrollDeferred = desktopPresentation;
    var frame = hostInput.publishFrame(scrollDeferred, true);
    if (hostInput.get("frameRevision") == before) {
        trace("PASS desktop wheel deferred ordinary painting while moving");
    }
};


// EN: Deliver a native SDL burst at a point on the desktop, then check the first reverse step.
// RU: Передать пачку SDL в точке рабочего стола и проверить первый шаг в обратную сторону.
pollDesktopScrollProbe = function() {
    var lane = desktopChromeWorkers[2];
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        if (scrollPhase == 0 && !lane.pending && !desktopLocalScroll && desktopFrontWidth > 320) {
            scrollPhase = 1;
            var dismissed = _root.dismissDesktopWelcome();
            scrollSent = lane.sent;
            trace("DESKTOP_WHEEL 85 120");
        }
        if (scrollPhase == 1 && desktopLocalScroll == 40 && lane.sent == scrollSent + 1) {
            scrollPhase = 9;
            trace("PASS desktop wheel overscroll skipped all edge work and preserved reversal");
            var deferred = _root.checkDesktopWheelDeferral();
        }
        if (scrollPhase == 9 && !desktopCameraPaintTimer && hostInput.get("frameRevision") > scrollDeferred) {
            scrollPhase = 2;
            trace("PASS desktop wheel resumed ordinary painting after idle");
            var opened = desktopChromeCommands.push([1, 28, ""]);
        }
        var resized = _root.checkDesktopResizeProbe();
        var dialog = _root.checkDesktopQuitProbe();
        if (getTimer() > scrollDeadline && (scrollPhase < 7 || scrollPhase == 9)) {
            trace("FAIL desktop wheel phase " + scrollPhase + " pos " + desktopLocalScroll + " sent " + (lane.sent - scrollSent));
            scrollPhase = 7;
        }
        if (scrollPhase == 7) {
            var quit = desktopChromeCommands.push([1, 7, ""]);
            scrollPhase = 8;
        }
    }
    if (scrollPhase != 8) {
        var next = setTimeout(_root.pollDesktopScrollProbe, 25);
    }
};
// EN: Compare the editor and floating control extents after a viewport resize.
// RU: Сравнить размеры редактора и пульта после изменения области вывода.
checkDesktopResizeProbe = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (scrollPhase == 2 && editor.frame && editor.language == "limbo" && !editor.pending) {
        scrollPhase = 3;
        var text = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, "unsaved"], false);
    }
    if (scrollPhase == 3 && editor.frame[2] == "unsaved" && !editor.pending) {
        scrollPhase = 4;
        var remote = _root.showDesktopDebugRemote();
        scrollWidth = desktopFrontWidth + 160;
        scrollEditorWidth = editor.pane._hitWidth;
        scrollEditorHeight = editor.pane._hitHeight;
        var toggled = _root.toggleDesktopFloatingNote(desktopDebugRemote);
        var resized = _root.prepareDesktopResize(scrollWidth, desktopFrontHeight + 80);
    }
    if (scrollPhase == 4 && desktopFrontWidth == scrollWidth && editor.pane._hitWidth == scrollEditorWidth &&
        editor.pane._hitHeight == scrollEditorHeight && desktopDebugRemote.pane._hitWidth == 196 &&
        desktopDebugRemote.pane._hitHeight == 164) {
        scrollPhase = 5;
        var requested = _root.dispatchDesktopChromeCommand(1, 7);
    }
};


// EN: Cancel the compact quit dialog by clicking its actual on-screen button.
// RU: Отменить выход нажатием видимой кнопки компактного диалога.
checkDesktopQuitProbe = function() {
    var editor = desktopEditors[desktopEditorActive];
    var drawer = desktopFront.getInstanceAtDepth(desktopDialogLayerDepth);
    if (scrollPhase == 5 && drawer.item151._hitHeight == 91 && drawer.item152 && drawer.item153) {
        scrollPhase = 6;
        var click = [];
        click.x = 5;
        click.y = 5;
        var mapped = drawer.item153.localToGlobal(click);
        trace("CRASH_CLICK " + Math.round(click.x) + " " + Math.round(click.y));
    }
    if (scrollPhase == 6 && !drawer.item153 && editor.frame[2] == "unsaved") {
        scrollPhase = 7;
        trace("PASS resize retained window geometry and Cancel kept unsaved text");
    }
};


var desktopScrollProbe = setTimeout(_root.pollDesktopScrollProbe, 25); // First desktop poll.
