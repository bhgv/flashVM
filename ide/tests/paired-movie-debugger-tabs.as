// Copyright (c) 2026 bhgv
// EN: Exercise the source tab bar against two real mapped movie stops.
// RU: Проверить полосу исходников на двух настоящих остановках ролика.


// EN: Click an actual tab-strip button through the existing floating-editor input path.
// RU: Нажать на нарисованную кнопку полосы через штатный ввод плавающего редактора.
pairedDebugSourceButton = function(draft, id) {
    var bar = draft.pane.debugTabs;
    var button = bar.getInstanceAtDepth(id);
    var point = [];
    point.x = bar._x + button._x + 5;
    point.y = bar._y + button._y + 6;
    var transformed = draft.pane.localToGlobal(point);
    var clicked = _root.pressDesktopClipWindow(draft, point.x, point.y);
};


// EN: Require automatic opening, both filenames, restored cursors, and an unchanged stop.
// RU: Проверить автооткрытие, оба имени, восстановление каретки и сохранение остановки.
pairedMovieDebugTabs = function(editor, guest, draft) {
    var group = editor.movieSourceGroup;
    if (!(movieDebugTestPhase - 13) * !(guest.debugStop - 7) * !!draft.frame *
        !(draft.executionLine - 1) * !(group.tabs.length - 2) * !(draft.tab[0] - 1)) {
        var first = draft.pane.debugTabs.getInstanceAtDepth(5).label.text;
        var second = draft.pane.debugTabs.getInstanceAtDepth(6).label.text;
        if ((first.indexOf("frame-1.as") + 1) * (second.indexOf("frame-2.as") + 1)) {
            var caret = draft.frame[5][4];
            group.secondCaret = caret;
            var back = _root.pairedDebugSourceButton(draft, 1);
            movieDebugTestPhase = 14;
        }
    }
    if (!(movieDebugTestPhase - 14) * !!draft.frame * !draft.tab[0] * !draft.executionLine *
        !group.cursor * !(guest.debugStop - 7) *
        !(draft.frame[5][4] - draft.debugText.indexOf("trace("))) {
        var forward = _root.pairedDebugSourceButton(draft, 2);
        movieDebugTestPhase = 15;
    }
    if (!(movieDebugTestPhase - 15) * !!draft.frame * !(draft.tab[0] - 1) * !(draft.executionLine - 1) *
        !(draft.frame[5][4] - group.secondCaret) * !(group.cursor - 1) * !(group.history.length - 2)) {
        var first = _root.pairedDebugSourceButton(draft, 5);
        movieDebugTestPhase = 16;
    }
    if (!(movieDebugTestPhase - 16) * !!draft.frame * !draft.tab[0] * !(guest.debugStop - 7) *
        !(group.history.length - 3) * !(group.cursor - 2)) {
        trace("PASS movie debugger followed source tabs and restored backward and forward visits");
        movieDebugTestPhase = 30;
    }
};

// EN: Publish the same resolved path packet Limbo sends for a stopped attached target.
// RU: Передать пакет разрешённого пути, который Limbo выдаёт для остановленной цели.
sendPairedAttachedLocation = function(which, reset) {
    var paths = ["2f61747461636865642d6f6e652e6173", "2f61747461636865642d74776f2e62"];
    var kind = ["avm1", "dis"][which];
    var data = "2 0 " + paths[which] + " - " + kind + "\n";
    var flags = 168 + 64 * !!reset;
    var packet = "00000000000000000000000000000" + _root.desktopEditorWord(flags) +
        _root.desktopEditorWord(0) + _root.desktopEditorWord(data.length) + data;
    var received = _root.recvDesktopWatch(packet);
};


// EN: Require actual workspace reads through VFS and duplicate stop handling.
// RU: Проверить реальные чтения VFS и повторную публикацию остановки.
pairedAttachedSourceTabs = function() {
    var group = desktopWatch.sourceGroup;
    var draft = group.active;
    if (!(movieDebugTestPhase - 17) * !!draft.frame * !draft.debugText.indexOf("var one") *
        !(draft.executionLine - 2) * (draft.pane.breakpointMarks.text.indexOf("▶") + 1)) {
        var scrolled = _root.queueDesktopEditorJob(draft, ["scrollTo", 3], false);
        movieDebugTestPhase = 22;
    }
    if (!(movieDebugTestPhase - 22) * !(draft.frame[7] - 3)) {
        var next = _root.sendPairedAttachedLocation(1, false);
        movieDebugTestPhase = 18;
    }
    if (!(movieDebugTestPhase - 18) * !!draft.frame * !draft.debugText.indexOf("implement Test") *
        !(group.tabs.length - 2) * !(draft.executionLine - 2)) {
        var back = _root.pairedDebugSourceButton(draft, 1);
        movieDebugTestPhase = 19;
    }
    if (!(movieDebugTestPhase - 19) * !!draft.frame * !draft.tab[0] * !(draft.frame[7] - 3)) {
        var duplicate = _root.sendPairedAttachedLocation(1, false);
        movieDebugTestPhase = 20;
    }
    if (!(movieDebugTestPhase - 20) * !!group.active.frame * !group.active.tab[0] *
        !(group.history.length - 2)) {
        var forward = _root.pairedDebugSourceButton(group.active, 2);
        movieDebugTestPhase = 21;
    }
    if (!(movieDebugTestPhase - 21) * !!draft.frame * !(draft.tab[0] - 1) *
        !(draft.executionLine - 2) * !(group.cursor - 1)) {
        trace("PASS attached source locations opened VFS files and preserved history");
        var opened = _root.openDesktopDebugSourceEditor(draft, 2);
        movieDebugTestPhase = 40;
    }
    if (movieDebugTestPhase == 40) {
        var editor = desktopEditors[desktopEditorActive];
        var header = "implement Test;\n";
        if (editor.path == "/attached-two.b" && editor.language == "limbo" && editor.frame &&
            editor.frame[5][4] == header.length) {
            trace("PASS attached source opened in the ordinary language editor at the selected line");
            var closed = _root.hideDesktopDebugTabs(group, false);
            movieDebugTestPhase = 11;
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
};
