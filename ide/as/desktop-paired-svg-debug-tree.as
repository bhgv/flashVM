// Copyright (c) 2026 bhgv
// EN: Maintain an IDE-owned view and history of the live MovieClip tree.
// RU: Вести в IDE дерево живых MovieClip и историю переходов между ними.


// EN: Return the current debugger's model, creating it for a new guest.
// RU: Вернуть модель отладчика и создать её для нового гостя.
desktopMovieClipTree = function(editor) {
    var tree = editor.movieClipTree;
    if (!tree) {
        tree = [];
        tree.rows = [];
        tree.byId = [];
        tree.children = [];
        tree.closed = [];
        tree.history = [0];
        tree.cursor = 0;
        tree.scroll = 0;
        tree.frameFirst = 0;
        tree.frameRows = [];
        tree.focus = 0;
        tree.selected = 0;
        tree.ack = 0;
        editor.movieClipTree = tree;
    }
    return tree;
};


// EN: Request a selection, focus or frozen hit test; retain a second tap until the owner replies.
// RU: Запросить выделение, переход или проверку пикселя; сохранить второй щелчок до ответа.
requestDesktopMovieClip = function(editor, kind, value, y, visit) {
    var tree = _root.desktopMovieClipTree(editor);
    var guest = editor.sceneMovie;
    var accepted = false;
    if (tree.pending) {
        tree.next = [kind, value, y, visit];
    } else {
        if (editor.remoteMovie) {
            accepted = _root.requestDesktopAttachedClip(editor, kind, value, y);
        } else {
            if (kind == 2) {
                accepted = guest.scene(kind, value, y);
            } else {
                accepted = guest.scene(kind, value);
            }
        }
        if (accepted) {
            tree.pending = [kind, value, visit];
            if (!editor.remoteMovie) {
                var scheduled = _root.wakeDesktopSVGDebug(editor);
            }
        }
    }
    return accepted;
};


// EN: Open the focused instance's mapped frame script in the shared source tabs.
// RU: Открыть скрипт кадра выбранного экземпляра в общих вкладках исходников.
openDesktopMovieClipScript = function(editor, row) {
    if (row) {
        var opened = _root.openDesktopMovieClipLocation(editor, row[5], row[6], row[9]);
    }
};


// EN: Open the catalog's exact mapped file for a local or attached clip.
// RU: Открыть точный файл из каталога локального или подключённого клипа.
openDesktopMovieClipLocation = function(editor, unit, line, path) {
    if (editor.remoteMovie && line > 0 && path) {
        var opened = _root.openDesktopAttachedClipSource(path, line);
    }
    if (!editor.remoteMovie && unit > 0 && line > 0 && path) {
        var group = editor.movieSourceGroup;
        if (!group) {
            group = _root.makeDesktopDebugTabs(editor, false);
            editor.movieSourceGroup = group;
        }
        var tab = _root.desktopDebugTab(group, unit * 1, path, "as2");
        var opened = _root.visitDesktopDebugTab(group, tab, line * 1, 0, true);
    }
};


// EN: Decode the latest detached hierarchy and reconcile replies with navigation history.
// RU: Декодировать последний снимок дерева и согласовать ответы с историей переходов.
syncDesktopMovieClipTree = function(editor) {
    var tree = _root.desktopMovieClipTree(editor);
    var guest = editor.sceneMovie;
    var changed = false;
    var old = tree.focus;
    if (guest.debugScene && tree.revision != guest.debugSceneRevision) {
        tree.revision = guest.debugSceneRevision;
        var lines = guest.debugScene.split("\n");
        var view = lines[0].split("\t");
        tree.focus = view[0] * 1;
        tree.selected = view[1] * 1;
        tree.box = [view[2] * 1, view[3] * 1, view[4] * 1, view[5] * 1];
        tree.truncated = view[6] == "1";
        tree.rows = [];
        tree.byId = [];
        tree.children = [];
        tree.frameRows = [];
        tree.depthRows = [];
        tree.framesPartial = false;
        var at = 1;
        while (at < lines.length) {
            var row = lines[at].split("\t");
            if (row[0] == "F") {
                var added = tree.frameRows.push(row);
            } else {
                if (row[0] == "L") {
                    var added = tree.depthRows.push(row);
                } else {
                    if (row[0] == "!") {
                        tree.framesPartial = true;
                    } else {
                        if (row[11] == "1" && editor.movieClipDictionary) {
                            row.projectSymbol = editor.movieClipDictionary["symbol:" + row[10]];
                        }
                        var added = tree.rows.push(row);
                        tree.byId["clip:" + row[0]] = row;
                        tree.children["clip:" + row[1]] = true;
                    }
                }
            }
            at = at + 1;
        }
        changed = true;
    }
    if (guest.debugSceneAck && tree.ack != guest.debugSceneAck) {
        tree.ack = guest.debugSceneAck;
        var reply = tree.pending;
        tree.pending = false;
        if (reply && reply[0] != 0 && old != tree.focus) {
            if (reply[2] >= 0 && tree.history[reply[2]] == tree.focus) {
                tree.cursor = reply[2];
            } else {
                var end = tree.cursor + 1;
                tree.history = tree.history.slice(Math.max(0, end - 127), end);
                var added = tree.history.push(tree.focus);
                tree.cursor = tree.history.length - 1;
            }
            tree.scroll = 0;
            tree.frameFirst = 0;
            tree.openScript = true;
        }
        var queued = tree.next;
        tree.next = false;
        if (queued) {
            var accepted = _root.requestDesktopMovieClip(editor, queued[0], queued[1], queued[2], queued[3]);
        }
    }
    return changed;
};


// EN: Return the next live visit index in either direction, skipping vanished instances.
// RU: Вернуть индекс живого клипа в выбранном направлении, пропуская исчезнувшие.
desktopMovieClipVisit = function(tree, direction) {
    var index = tree.cursor + direction;
    var found = 0 - 1;
    while (found < 0 && index >= 0 && index < tree.history.length) {
        var id = tree.history[index];
        if (id != tree.focus && (id == 0 || tree.byId["clip:" + id])) {
            found = index;
        }
        index = index + direction;
    }
    return found;
};


// EN: Route a double tap in copied stage pixels to the paused owner's hit test.
// RU: Направить двойной щелчок в пикселях снимка проверке попадания на остановке.
pressDesktopPausedMovieClip = function(editor, point) {
    var tree = _root.desktopMovieClipTree(editor);
    var stop = editor.sceneMovie.debugStop;
    var now = getTimer();
    var previous = tree.stageTap;
    if (previous && previous[0] == stop && now - previous[1] <= 380 &&
        Math.abs(previous[2] - point[1]) <= 6 && Math.abs(previous[3] - point[2]) <= 6) {
        tree.stageTap = false;
        var requested = _root.requestDesktopMovieClip(editor, 2, point[1], point[2], 0 - 1);
    } else {
        tree.stageTap = [stop, now, point[1], point[2]];
    }
};
