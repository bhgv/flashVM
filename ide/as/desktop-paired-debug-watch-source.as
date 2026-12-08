// Copyright (c) 2026 bhgv
// EN: Route a copied stopped location to the normal IDE source owner.
// RU: Передавать копию позиции остановки штатному владельцу исходника в IDE.


// EN: Ask the active source owner for its caret line before placing or clearing a point.
// RU: Узнать строку курсора у активного владельца исходника для установки или снятия точки.
routeDesktopSourceBreakpoint = function(action) {
    var editor = desktopEditors[desktopEditorActive];
    var source = !!editor.frame * !!editor.focused * !!editor.path *
        (!editor.language.indexOf("as1") + !editor.language.indexOf("as2"));
    if (source) {
        var queued = _root.queueDesktopEditorJob(editor, ["breakPoint"], function(point) {
            if (!editor.closed * Math.max(0, point[2])) {
                var target = _root.desktopEditorWord(editor.slot) + _root.desktopEditorWord(editor.instance);
                var sent = desktopChromeCommands.push([1, action, target + _root.desktopEditorWord(point[2])]);
            }
        }, false);
    }
    return source;
};


// EN: Separate optional source metadata from the existing reference graph.
// RU: Отделить необязательные данные исходника от существующего графа ссылок.
desktopWatchSource = function(watch, rows, hasSource) {
    watch.path = "";
    watch.functionName = "";
    watch.line = 0;
    watch.column = 0;
    watch.avm1 = false;
    watch.locals = [];
    if (hasSource) {
        var newline = rows.indexOf("\n");
        if (newline + 1) {
            var parts = rows.substr(0, newline).split(" ");
            if (!(parts.length - 5)) {
                watch.line = parts[0] * 1;
                watch.column = parts[1] * 1;
                watch.path = _root.desktopWatchText(parts[2], 512);
                watch.functionName = _root.desktopWatchText(parts[3], 256);
                watch.avm1 = !parts[4].indexOf("avm1");
                var names = parts[4].split(",");
                var at = 0;
                while (Math.max(0, Math.min(names.length, 32) - at)) {
                    var part = names[at].split(":");
                    if (!(part.length - 2) * Math.max(0, part[0] * 1)) {
                        watch.locals[part[0]] = _root.desktopWatchText(part[1]);
                    }
                    at = at + 1;
                }
            }
            rows = rows.substr(newline + 1);
        }
    }
    return rows;
};


// EN: Detach the pending navigation before cancelling its retained AS worker.
// RU: Отсоединить ожидающий переход перед отменой удерживаемого потока AS.
retireDesktopWatchNavigation = function() {
    var pending = desktopWatchNavigation;
    desktopWatchNavigation = false;
    if (pending[8]) {
        var stopped = pending[8].cancel();
    }
};


// EN: Paint actions available for this stop and return the first row's height.
// RU: Нарисовать доступные для остановки действия и вернуть верх списка строк.
desktopWatchSourceControls = function(canvas, watch, width) {
    var top = 23;
    if (watch.path) {
        var commands = canvas.createEmptyMovieClip("source", 4);
        var ids = [1];
        var labels = ["Source " + watch.line];
        if (watch.symbol) {
            var definition = ids.push(2, 3);
            var captions = labels.push("Definition", "Next use");
        }
        var painted = _root.paintDesktopSVGSceneRow(commands, 23, width, ids, labels);
        top = 45;
    }
    return top;
};


// EN: Open or focus the resolved source through the ordinary workspace command.
// RU: Открыть или выбрать разрешённый исходник обычной командой рабочей области.
desktopWatchGo = function(watch, action) {
    if (watch.localEditor) {
        var local = _root.navigateDesktopMovieSource(watch, action);
    } else {
        if (!!watch.path * (!!watch.symbol + !(action - 1))) {
            var retired = _root.retireDesktopWatchNavigation();
            desktopWatchNavigationSerial = desktopWatchNavigationSerial + 1;
            var request = [watch.path, action, watch.symbol, watch.functionName, watch.line, watch.column,
                false, desktopWatchNavigationSerial];
            desktopWatchNavigation = request;
            var selected = desktopEditors[desktopEditorActive];
            var started = _root.desktopWatchEditorReady(selected);
            if (!started) {
                var sent = desktopChromeCommands.push([7, 0, request[0]]);
            }
        }
    }
};


// EN: Dispatch only after the actual source is active and its worker has
// published a revision. Superseded stops and editor versions discard results.
// RU: Запустить после активации исходника и публикации ревизии его потоком.
// Результаты прежней остановки или ревизии отбрасываются.
desktopWatchEditorReady = function(editor) {
    var request = desktopWatchNavigation;
    var started = false;
    if (!!request * !request[6] * !!editor.frame * !!editor.focused *
        !editor.path.indexOf(request[0]) * !(editor.path.length - request[0].length)) {
        request[6] = true;
        started = true;
        if (!(request[1] - 1)) {
            editor.debugInspect = true;
            editor.codeRows = false;
            var tags = _root.paintDesktopCodeShelf(editor);
            desktopWatchNavigation = false;
            var queued = _root.queueDesktopEditorJob(editor, ["debugLine", editor.frame[6], request[4], request[5]], false);
        } else {
            var queued = _root.queueDesktopEditorJob(editor, ["snapshot", 65536], function(snapshot) {
                var inspected = _root.desktopWatchSearchSnapshot(request, editor, snapshot);
            }, false);
        }
    }
    return started;
};


// EN: Keep the worker alive until its result, a later command or a new stop.
// RU: Удерживать поток до результата, новой команды или смены остановки.
desktopWatchSearchSnapshot = function(request, editor, snapshot) {
    if (!!desktopWatchNavigation * !(desktopWatchNavigation[7] - request[7])) {
        var revision = snapshot[4];
        if (snapshot[3]) {
            var frontend = _root.desktopCodeFrontend();
            var search = _root.findDesktopWatchUse(snapshot[2], editor.language, frontend,
                request[2], request[3], request[1], editor.frame[5][4], 0);
            request[8] = search;
            var done = search.onDone(function(reply) {
                var current = _root.finishDesktopWatchNavigation(request, editor, revision, reply);
            });
        } else {
            var refused = _root.finishDesktopWatchNavigation(request, editor, revision, false);
        }
    }
};


// EN: Apply only an exact-revision token position or explain an unresolved jump.
// RU: Применить позицию только для точной ревизии или объяснить отказ перехода.
finishDesktopWatchNavigation = function(request, editor, revision, reply) {
    if (!!desktopWatchNavigation * !(desktopWatchNavigation[7] - request[7])) {
        request[8] = false;
        desktopWatchNavigation = false;
        if (!editor.closed * !(editor.frame[6] - revision)) {
            if (!!reply * !reply.status * Math.max(0, reply.value)) {
                var jumped = _root.queueDesktopEditorJob(editor, ["tagJump", revision, reply.value - 1], false);
            } else {
                desktopWatch.sourceNote = "No unambiguous " + request[2] + " location";
                var painted = _root.paintDesktopWatch();
                var shown = _root.presentDesktopEditor(_root.desktopRootWindow(desktopWatch.slot));
            }
        }
    }
};
