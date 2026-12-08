// Copyright (c) 2026 bhgv
// EN: Drive the stock Movie Debug command, source pane, steps and shutdown through Dis IDE.
// RU: Проверить штатные команды Movie Debug, окно исходника, шаги и закрытие через Dis IDE.

movieDebugTestPhase = 0; // EN/RU: Expected stop or source operation / ожидаемая остановка или переход.
movieDebugTestStart = getTimer(); // EN/RU: Test-wide deadline origin, ms / начало общего таймаута, мс.


// EN: Launch the scene and open the read-only compiled source at the initial stop.
// RU: Запустить сцену и открыть снимок собранного исходника на первой остановке.
pairedMovieDebugStart = function(editor, guest, watch) {
    if (!movieDebugTestPhase) {
        movieDebugTestPhase = 1;
        var tab = _root.pressDesktopSVGScene(editor, 4);
        if (editor.scenePalette.controls.getInstanceAtDepth(87)) {
            var launched = _root.pressDesktopSVGScene(editor, 87);
        }
    }
    var draft = editor.movieSource;
    if (!(movieDebugTestPhase - 1) * !(guest.debugStop - 1) * !(watch.line - 1) * !!watch.path *
        !!draft.frame * !!draft.pane.debugTabs) {
        var group = editor.movieSourceGroup;
        if (group.tabs.length == 2 && group.tabs[1][3] == "frame-2.as") {
            var pending = _root.putDesktopMoviePoint(editor, group.tabs[1][1], 1, true, false, "false");
            trace("PASS movie debugger listed the second script before it ran");
        }
        trace("PASS movie debugger frame " + watch.path + " " + watch.stack[0][0][2]);
        movieDebugTestPhase = 2;
    }
};


// EN: Click line six in the rendered debugger gutter.
// RU: Нажать на шестую строку в видимом поле точек.
pairedMovieDebugPoint = function(editor, guest, draft) {
    if (movieDebugTestPhase == 2 && draft.frame && draft.pane.breakpointMarks.text.indexOf("▶") >= 0) {
        var opened = _root.openDesktopDebugCondition(draft, 6);
        var typed = _root.handleDesktopDebugConditionKey(4, 0, 0, "value > 5 && value < 7", false);
        var submitted = _root.handleDesktopDebugConditionKey(1, 13, 1, "", false);
        movieDebugTestPhase = 3;
    }
    if (movieDebugTestPhase == 3 && guest.debugPointAck && !guest.debugPointStatus &&
        draft.pane.breakpointMarks.text.indexOf("◆") >= 0) {
        trace("PASS movie debugger accepted a line from the source pane");
        var resumed = _root.handleDesktopMovieDebugKey(editor, 1, 116, 1, false);
        movieDebugTestPhase = 4;
    }
};


// EN: Verify the nested stop and inspect a function local after executing its assignment.
// RU: Проверить вложенную остановку и локальную переменную после присваивания.
pairedMovieDebugNested = function(editor, guest, watch, draft) {
    if (!(movieDebugTestPhase - 4) * !(guest.debugStop - 2) * !(watch.line - 6) *
        !(watch.stack.length - 2)) {
        if (!guest.control(4, 1)) {
            var stepped = _root.handleDesktopMovieDebugKey(editor, 1, 122, 1, false);
            movieDebugTestPhase = 5;
        }
    }
    if (!(movieDebugTestPhase - 5) * !(guest.debugStop - 3) * !(watch.line - 7) *
        !!draft.frame * !(draft.executionLine - 7)) {
        if (_root.pairedMovieDebugGraph(watch) * _root.pairedMovieWatchControls(watch, draft)) {
            trace("PASS movie debugger exposed locals and a navigable alias graph");
            trace("PASS movie debugger offered a source tooltip and Watch pins");
            var defined = _root.desktopWatchGo(watch, 2);
            movieDebugTestPhase = 6;
        }
    }
};


// EN: Require exact declaration and use offsets, then step out to the caller.
// RU: Проверить точные смещения объявления и вхождения, затем выйти к вызывающему коду.
pairedMovieDebugNavigation = function(editor, guest, watch, draft) {
    if (!(movieDebugTestPhase - 6) * !draft.navigation *
        !(draft.frame[5][4] - draft.debugText.indexOf("total ="))) {
        if (_root.pairedMovieWatchFinder(watch, draft)) {
            trace("PASS source caret revealed Watch values and live suggestions selected a nested field");
            var used = _root.desktopWatchGo(watch, 3);
            movieDebugTestPhase = 7;
        }
    }
    if (!(movieDebugTestPhase - 7) * !draft.navigation *
        !(draft.frame[5][4] - draft.debugText.indexOf("total;"))) {
        trace("PASS movie debugger navigated to declaration and use");
        var left = _root.controlDesktopMovieDebug(editor, 5);
        movieDebugTestPhase = 8;
    }
    if (!(movieDebugTestPhase - 8) * !(guest.debugStop - 4) * !(watch.line - 9) * !(watch.stack.length - 1)) {
        var stepped = _root.handleDesktopMovieDebugKey(editor, 1, 121, 1, false);
        movieDebugTestPhase = 9;
    }
    if (!(movieDebugTestPhase - 9) * !(guest.debugStop - 5) * !(watch.line - 10)) {
        var stepped = _root.controlDesktopMovieDebug(editor, 4);
        movieDebugTestPhase = 12;
    }
    if (!(movieDebugTestPhase - 12) * !(guest.debugStop - 6) * !(watch.line - 11)) {
        var path = watch.scopeTestPath;
        if (!!watch.changed[path] * !(watch.paths[path][0][4] * 1 - 8)) {
            trace("PASS movie debugger highlighted the changed subfield");
            if (_root.pairedMovieWatchDisplays(watch, draft)) {
                trace("PASS Watch displayed aliases, moved one card and shared the desktop camera");
            }
            var point = _root.putDesktopMoviePoint(editor, guest.debugUnit + 1, 1, true, false);
            var resumed = _root.controlDesktopMovieDebug(editor, 2);
            movieDebugTestPhase = 13;
        }
    }
};


// EN: Poll the real window state and end with the ordinary desktop shutdown packet.
// RU: Опросить состояние настоящих окон и завершить штатным запросом закрытия рабочего стола.
pollPairedMovieDebug = function() {
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.pending * !editor.queue.length) {
        var guest = editor.sceneMovie;
        var watch = editor.movieWatch;
        var draft = editor.movieSource;
        var ready = _root.pairedMovieDebugStart(editor, guest, watch);
        var placed = _root.pairedMovieDebugPoint(editor, guest, draft);
        var entered = _root.pairedMovieDebugNested(editor, guest, watch, draft);
        var navigated = _root.pairedMovieDebugNavigation(editor, guest, watch, draft);
        var tabs = _root.pairedMovieDebugTabs(editor, guest, draft);
        var edit = _root.pairedMovieEditSource(editor, guest, draft);
        var rebuilt = _root.pairedMovieCheckRebuild(editor, guest, draft);
        if (!(movieDebugTestPhase - 10) * (guest.output.indexOf("DONE 7") + 1) * (guest.output.indexOf("FRAME TWO") + 1)) {
            trace("PASS movie debugger returned to the caller and resumed");
            movieDebugTestPhase = 17;
            var closed = _root.stopDesktopSVGTest(editor);
            var first = _root.sendPairedAttachedLocation(0, true);
        }
    }
    var attached = _root.pairedAttachedSourceTabs();
    var edited = _root.pairedAttachedSourceEdit();
    if (movieDebugTestPhase - 11) {
        if (Math.max(0, 25000 - getTimer() + movieDebugTestStart)) {
            var scheduled = setTimeout(_root.pollPairedMovieDebug, 40);
        } else {
            trace("FAIL movie debugger phase " + movieDebugTestPhase + " | " + editor.sceneNotice +
                " | stop " + editor.sceneMovie.debugStop + " | unit " + editor.sceneMovie.debugUnit +
                " | line " + editor.sceneMovie.debugLine + " | point " + editor.sceneMovie.debugPointStatus +
                " | " + editor.sceneMovie.output + " | edit " + editor.debugEditTest[2].tab.edit.message +
                " | desktop " + desktopReady + "/" + !!editor.frame + "/" + !!editor.task +
                "/" + !!editor.pending + "/" + editor.queue.length +
                " | Watch " + editor.movieWatch.selected + " finder " + editor.movieWatch.search.query +
                _root.pairedMovieWorkspaceStatus());
            var closed = _root.stopDesktopSVGTest(editor);
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
};

movieDebugTestTimer = setTimeout(_root.pollPairedMovieDebug, 40); // EN/RU: First probe / первый опрос.
