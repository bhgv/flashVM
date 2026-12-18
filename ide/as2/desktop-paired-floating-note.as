// Copyright (c) 2026 bhgv
// EN: Keep reference and test output windows independent of their source panes.
// RU: Хранить окна справки и вывода проверки независимо от исходных панелей.


// EN: Place a floating window within the usable desktop while keeping its title reachable.
// RU: Разместить плавающее окно в рабочей области и оставить доступным заголовок.
placeDesktopFloatingPane = function(owner, x, y, width, height) {
    var pane = owner.pane;
    pane._x = Math.round(Math.max(0 - 4096, Math.min(x, width + 4096)));
    pane._y = Math.round(Math.max(0, Math.min(y, height * 7 - 24)));
    if (!owner.maximized) {
        owner.x = pane._x;
        owner.y = pane._y;
    }
};


// EN: Return the maximized rectangle for windows in the independent floating layer.
// RU: Вернуть прямоугольник разворота для независимого плавающего слоя.
desktopFloatingMaxRect = function(width, height) {
    var layer = desktopFront.windows.floatingCode;
    var start = _root.desktopCodeLocal(layer, 84, 0);
    var end = _root.desktopCodeLocal(layer, width - 68, height - 12);
    return [start.x, start.y, Math.max(100, end.x - start.x), Math.max(80, end.y - start.y)];
};


// EN: Recognize two nearby completed title clicks in the same floating window.
// RU: Распознать два близких завершённых щелчка по заголовку одного окна.
tapDesktopFloatingTitle = function(owner, x, y) {
    var time = hostInput.get("timeMs");
    var previous = owner.titleTap;
    var match = !!previous * !Math.max(0, time - previous[2] - 380) *
        !Math.max(0, Math.abs(x - previous[0]) + Math.abs(y - previous[1]) - 8);
    owner.titleTap = [x, y, time];
    if (match) {
        owner.titleTap = false;
    }
    return match;
};


// EN: Bind the same window and scroll position to new scene clips or a changed extent.
// RU: Привязать прежнее окно и прокрутку к новому снимку или размеру сцены.
bindDesktopFloatingNote = function(note, width, height) {
    var pane = note.pane;
    var layer = desktopFront.windows.floatingCode;
    var wide = note.width;
    var high = note.height;
    var x = note.x;
    var y = note.y;
    if (note.maximized) {
        var rect = note.maxRect;
        x = rect[0];
        y = rect[1];
        wide = rect[2];
        high = rect[3];
    }
    if (!pane || pane._hitWidth != wide || pane._hitHeight != high || note.front != desktopFrontDepth) {
        var top = 1;
        if (pane) {
            top = pane.details.scroll;
            if (note.reference) {
                note.reference.history[note.reference.index][4] = top;
            }
            var removed = _root.removeDesktopFloatingPane(pane);
        }
        pane = _root.createDesktopFloatingPane(layer, "floatingNote" + note.id);
        pane._desktopNote = note;
        pane._hitWidth = wide;
        pane._hitHeight = high;
        pane._dragRasterKey = 57344 + note.id;
        pane._dragRasterWidth = wide;
        pane._dragRasterHeight = high;
        pane._dragRasterHeader = 24;
        note.pane = pane;
        note.front = desktopFrontDepth;
        var skin = _root.drawDesktopChromeItem(pane, 1, 1, [0, 0, wide, high], 4, "", true);
        var title = _root.desktopCodeText(pane, "caption", 2, 8, 3, wide - 62 - 76 * !!note.preview, 20, 16777215);
        title.text = note.title;
        var details = _root.desktopCodeText(pane, "details", 3, 8, 27, wide - 16, high - 34, 2107702);
        details.multiline = true;
        details.wordWrap = !note.crashSource;
        var contents = _root.setDesktopFloatingContents(note);
        details.scroll = Math.max(1, Math.min(details.maxscroll, top));
        if (!note.debugRemote) {
            var maximize = _root.paintDesktopSVGSceneButton(pane, 4, "□", [wide - 54, 3, 24, 19], false);
        }
        var close = _root.paintDesktopSVGSceneButton(pane, 5, "×", [wide - 27, 3, 24, 19], false);
        if (note.crashReport) {
            title._width = wide - 198;
            var previous = _root.paintDesktopSVGSceneButton(pane, 9, "‹", [wide - 166, 3, 24, 19], false);
            var next = _root.paintDesktopSVGSceneButton(pane, 10, "›", [wide - 139, 3, 24, 19], false);
            var copy = _root.paintDesktopSVGSceneButton(pane, 8, "Copy", [wide - 112, 3, 54, 19], false);
        }
        if (note.preview) {
            if (note.preview.sceneDebug) {
                var controls = _root.paintDesktopSVGDebugButtons(pane, wide, note.preview.remoteMovie);
            } else {
                var log = _root.paintDesktopSVGSceneButton(pane, 7, "Output", [wide - 130, 3, 73, 19], false);
            }
            var painted = _root.paintDesktopMovieWindow(note);
        }
        if (note.debugRemote) {
            var remote = _root.paintDesktopDebugRemote(pane, wide);
        }
        if (note.debugWatch) {
            var drawn = _root.paintDesktopWatchPane(note.debugWatch, pane, details, []);
        }
    }
    if (note.maximized) {
        pane._x = x;
        pane._y = y;
    } else {
        var moved = _root.placeDesktopFloatingPane(note, x, y, width, height);
    }
};


// EN: Rebind live notes after the desktop replaces its floating layer.
// RU: Перепривязать открытые окна после замены плавающего слоя стола.
bindDesktopFloatingNotes = function(width, height) {
    var at = 0;
    while (at < desktopNotes.length) {
        var note = desktopNotes[at];
        if (note) {
            var bound = _root.bindDesktopFloatingNote(note, width, height);
        }
        at = at + 1;
    }
};


// EN: Refresh text without changing the note geometry. Logs follow their newest lines.
// RU: Обновить текст без изменения геометрии. Журнал следует за последними строками.
updateDesktopFloatingNote = function(note, text) {
    if (note && !note.closed) {
        note.text = text;
        var details = note.pane.details;
        var contents = _root.setDesktopFloatingContents(note);
        if (note.follow) {
            details.scroll = details.maxscroll;
        }
        var shown = _root.presentDesktopEditor(note.pane);
    }
};


// EN: Use rich text only for authored Markdown reference windows.
// RU: Включать оформление только для справочных окон из Markdown.
setDesktopFloatingContents = function(note) {
    var details = note.pane.details;
    if (note.reference) {
        var article = _root.paintDesktopReference(note);
    } else {
        if (note.crashReport) {
            var report = _root.paintDesktopCrashReportPage(note);
        } else {
            details.text = note.text;
        }
    }
};


// EN: Open a retained text window, or raise the existing one for this command.
// RU: Открыть отдельное текстовое окно или поднять уже открытое для этой команды.
openDesktopFloatingNote = function(note, title, text, x, y, follow, preview, content) {
    if (!note || note.closed) {
        var index = 0;
        while (!!desktopNotes[index]) {
            index = index + 1;
        }
        note = [];
        note.id = index;
        note.title = title;
        note.text = text;
        note.width = 380;
        note.height = 195;
        note.follow = follow;
        if (content == "crashReport" || content == "crashSource") {
            note.crashReport = content == "crashReport";
            note.crashSource = content == "crashSource";
            note.width = 650;
            note.height = 340;
        } else {
            if (content == "debugRemote") {
                note.debugRemote = true;
                note.width = 196;
                note.height = 164;
            }
            if (content && !note.debugRemote) {
                note.reference = content;
                note.width = 475;
                note.height = 328;
            }
        }
        if (preview) {
            note.preview = preview;
            var available = _root.desktopFloatingMaxRect(desktopFrontWidth, desktopFrontHeight);
            note.width = Math.min(574, Math.floor(available[2]));
            note.height = Math.min(372, Math.floor(available[3]));
        }
        if (!note.debugRemote) {
            note.width = Math.min(note.width, desktopFrontWidth - 8);
            note.height = Math.min(note.height, desktopFrontHeight - 8);
        }
        var started = _root.startDesktopFloatingWindowPlacement(note, preview.pane, x, y, !!preview);
        desktopNotes[index] = note;
    }
    var bound = _root.bindDesktopFloatingNote(note, desktopFrontWidth, desktopFrontHeight);
    var pane = note.pane;
    var raised = pane.swapDepths(pane._parent.getNextHighestDepth());
    var updated = _root.updateDesktopFloatingNote(note, text);
    var shown = _root.presentDesktopEditor(false, true);
    return note;
};
