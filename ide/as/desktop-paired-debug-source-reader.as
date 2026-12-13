// Copyright (c) 2026 bhgv
// EN: Reuse the read-only editor window for one tab while retaining other source views.
// RU: Показывать одну вкладку в редакторе, сохраняя виды остальных исходников.


// EN: Return one bounded UTF-8 snapshot. A missing path permits the SDK fallback.
// Other read failures produce an unavailable tab without throwing in the worker.
// RU: Вернуть один ограниченный снимок UTF-8. Если пути нет, проверить SDK.
// Прочие ошибки чтения оставляют вкладку недоступной без исключения в потоке.
asinc function readDesktopAttachedSource(paths) {
    var status = 1;
    var index = 0;
    var result = "";
    while (vfs && vfs.readText && status == 1 && index < paths.length) {
        var source = vfs.readText(paths[index], 262144);
        status = source[0];
        if (status == 0) {
            result = "k" + source[1];
        }
        index = index + 1;
    }
    return result;
}


// EN: Read a tab from the current namespace, the Limbo SDK, or its embedded SWD.
// RU: Прочитать вкладку из текущего пространства, SDK Limbo или вложенного SWD.
queueDesktopAttachedSource = function(tab) {
    var task = false;
    if (tab.embedded) {
        task = _root.readDesktopAttachedSWD(tab.embedded, _root.desktopFrameUTF8Text);
    } else {
        var path = tab[2];
        var paths = [path];
        if (tab[4] == "limbo" && path.indexOf("/include/limbo/") == 0) {
            paths = _root.desktopCodeIncludePaths("", [path, false], tab[4]);
        }
        task = _root.readDesktopAttachedSource(paths);
    }
    return task;
};


// EN: Hide the reader without forgetting the tabs, visit positions or window geometry.
// RU: Скрыть редактор, сохранив вкладки, позиции истории и геометрию окна.
hideDesktopDebugTabs = function(group, retainView) {
    var draft = group.active;
    if (draft) {
        if (retainView) {
            var saved = _root.saveDesktopDebugVisit(group);
        }
        if (draft.check) {
            var canceled = draft.check.cancel();
        }
        if (draft.navigationTask) {
            var canceled = draft.navigationTask.cancel();
        }
        if (desktopClipFocus && desktopClipFocus.windowId == draft.windowId) {
            desktopClipFocus = false;
        }
        if (draft.layoutWorker) {
            var stopped = draft.layoutWorker.close();
        }
        var retired = _root.retireDesktopEditor(draft);
        var removed = _root.removeDesktopFloatingPane(draft.pane);
        group.active = false;
        if (!group.remote) {
            group.owner.movieSource = false;
        }
    }
};


// EN: Start the ordinary editor worker at the saved selection and viewport.
// RU: Запустить штатный поток редактора с сохранённым выделением и видом.
startDesktopDebugTab = function(draft, text) {
    draft.debugText = text;
    draft.message = "";
    var view = draft.initialView;
    var limit = text.scalarCount(0, text.length);
    var anchor = Math.min(view[0] | 0, limit);
    var caret = Math.min(view[1] | 0, limit);
    var started = _root.startDesktopEditorWorker(draft, text, anchor, caret);
    draft.rows = 0;
    var resized = _root.resizeDesktopEditor(draft);
    if (view[2]) {
        var restored = _root.queueDesktopEditorJob(draft, ["scrollTo", view[2]], false);
    }
    if (draft.requestedLine) {
        var line = _root.revealDesktopMovieLine(draft, draft.requestedLine, draft.requestedColumn);
    }
    var navigation = _root.runDesktopMovieNavigation(draft);
};


// EN: Load the selected source. Only compiled units are cached across tab changes.
// RU: Загрузить выбранный исходник. Между вкладками кэшировать только собранные единицы.
loadDesktopDebugTab = function(draft) {
    var tab = draft.tab;
    var group = draft.debugGroup;
    if (group.remote) {
        var local = _root.desktopDebuggerSource(group, tab[2]);
        if (local) {
            tab.text = local[0];
            tab.loaded = true;
        }
    }
    if (tab.loaded) {
        var cached = _root.startDesktopDebugTab(draft, tab.text);
    } else {
        var task = false;
        if (group.remote) {
            task = _root.queueDesktopAttachedSource(tab);
        } else {
            task = _root.readDesktopMovieDebugSource(group.owner.movieDebugManifest, tab[1],
                _root.desktopFrameBytes, _root.desktopFrameUTF8Text);
        }
        draft.check = task;
        if (task) {
            var watched = task.onDone(function(reply) {
                if (!draft.closed && draft.check == task) {
                    draft.check = false;
                    draft.message = "Source unavailable";
                    var text = reply.value;
                    if (!reply.status && text && text.indexOf("k") == 0) {
                        tab.text = text.substr(1);
                        if (!group.remote) {
                            tab.loaded = true;
                        }
                        var started = _root.startDesktopDebugTab(draft, tab.text);
                    }
                    var shown = _root.showDesktopClipSource(draft);
                }
            });
        } else {
            draft.message = "Source unavailable";
        }
    }
};


// EN: Bind one tab to the window and optionally reveal a newly stopped line.
// RU: Привязать вкладку к окну и при необходимости показать новую строку остановки.
showDesktopDebugTab = function(group, visit, line, column, focus) {
    var draft = group.active;
    var tab = visit[0];
    if (tab[0] < group.first) {
        group.first = tab[0];
    }
    if (tab[0] >= group.first + Math.max(1, group.tabPage | 0)) {
        group.first = tab[0] - Math.max(1, group.tabPage | 0) + 1;
    }
    if (!draft || draft.tab[0] != tab[0]) {
        var focused = !!draft.focused;
        var retired = _root.hideDesktopDebugTabs(group, false);
        var geometry = group.geometry;
        draft = [];
        draft.debugGroup = group;
        draft.tab = tab;
        draft.editor = group.owner;
        desktopClipWindowSerial = desktopClipWindowSerial + 1;
        draft.windowId = desktopClipWindowSerial;
        draft.slot = 63 + group.remote;
        draft.number = tab[0];
        draft.debugSource = true;
        draft.debugUnit = tab[1];
        draft.path = tab[2];
        draft.language = tab[4];
        draft.title = tab[2];
        draft.queue = [];
        draft.worldPosition = group.positioned;
        draft.x = geometry[0];
        draft.y = geometry[1];
        draft.width = geometry[2];
        draft.codeShelfPreferred = group.shelfWidth;
        draft.height = geometry[3];
        draft.maximized = geometry[4];
        draft.maxRect = geometry[5];
        draft.initialView = visit[1];
        draft.horizontal = visit[1][3] | 0;
        draft.executionLine = 0;
        if (group.stopped && group.stopped[0] == tab[0]) {
            draft.executionLine = group.line;
        }
        draft.requestedLine = line;
        draft.requestedColumn = column;
        draft.message = "Reading source";
        group.active = draft;
        if (!group.remote) {
            group.owner.movieSource = draft;
        }
        var bound = _root.bindDesktopClipWindow(draft, desktopFrontWidth, desktopFrontHeight);
        var loaded = _root.loadDesktopDebugTab(draft);
        focus = focus || focused;
    } else {
        draft.executionLine = 0;
        if (group.stopped && group.stopped[0] == tab[0]) {
            draft.executionLine = group.line;
        }
        var marks = _root.paintDesktopBreakpoints(draft);
        if (line) {
            var revealed = _root.revealDesktopMovieLine(draft, line, column);
        } else {
            if (visit[1] && draft.task) {
                var restored = _root.queueDesktopEditorJob(draft, ["select", visit[1][0], visit[1][1]], false);
                var scrolled = _root.queueDesktopEditorJob(draft, ["scrollTo", visit[1][2]], false);
                var horizontal = _root.scrollDesktopSourceHorizontal(draft, visit[1][3]);
            }
        }
    }
    group.first = Math.max(0, Math.min(group.first, tab[0]), tab[0] - Math.max(1, group.tabPage) + 1);
    var bar = _root.paintDesktopDebugTabs(draft);
    if (focus) {
        var raised = _root.focusDesktopClipWindow(draft, true);
    } else {
        var shown = _root.presentDesktopEditor(draft.pane, true);
    }
    return draft;
};
