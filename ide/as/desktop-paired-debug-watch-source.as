// Copyright (c) 2026 bhgv
// EN: Route a copied stopped location to the normal IDE source owner.
// RU: Передавать копию позиции остановки штатному владельцу исходника в IDE.


// EN: Ask the active source owner for its caret line before placing or clearing a point.
// RU: Узнать строку курсора у активного владельца исходника для установки или снятия точки.
routeDesktopSourceBreakpoint = function(action) {
    var editor = desktopEditors[desktopEditorActive];
    var source = editor.frame && editor.focused && editor.path &&
        (editor.language == "as1" || editor.language == "as2");
    if (source) {
        var queued = _root.queueDesktopEditorJob(editor, ["breakPoint"], function(point) {
            if (!editor.closed && point[2] > 0) {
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
    watch.locals = [];
    watch.localKeys = [];
    watch.localCounts = [];
    if (hasSource) {
        var newline = rows.indexOf("\n");
        if (newline >= 0) {
            var parts = rows.substr(0, newline).split(" ");
            if (parts.length == 5) {
                watch.line = parts[0] * 1;
                watch.column = parts[1] * 1;
                watch.path = _root.desktopWatchText(parts[2], 512);
                watch.functionName = _root.desktopWatchText(parts[3], 256);
                watch.avm1 = parts[4].indexOf("avm1") == 0;
                var names = parts[4].split(",");
                var at = 0;
                while (at < names.length && at < 384) {
                    var part = names[at].split(":");
                    if (part.length == 2 && part[0] * 1 > 0) {
                        watch.locals[part[0]] = _root.desktopWatchText(part[1]);
                        watch.localKeys[part[0]] = part[1];
                        watch.localCounts[part[1]] = (watch.localCounts[part[1]] | 0) + 1;
                    }
                    at = at + 1;
                }
            }
            rows = rows.substr(newline + 1);
        }
    }
    return rows;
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


// EN: Use the target's source stack for both explicit viewing and lexical navigation.
// RU: Использовать стопку исходников цели для просмотра и переходов по объявлениям.
desktopWatchGo = function(watch, action) {
    var draft = false;
    if (watch.localEditor) {
        draft = _root.openDesktopMovieSource(watch.localEditor, false, action > 1);
    } else {
        draft = _root.openDesktopAttachedSource(watch, true, action > 1);
    }
    var navigation = _root.navigateDesktopDebugBinding(draft, watch, action);
};
