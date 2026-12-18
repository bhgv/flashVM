// Copyright (c) 2026 bhgv
// EN: Rebuild an edited local debug target while retaining its UI and breakpoints.
// RU: Пересобирать изменённую цель, сохраняя окна и точки останова.


// EN: Preserve the compiled baseline across multiple applies to the same unit.
// RU: Сохранять последний собранный исходник после нескольких применений правок.
recordDesktopDebugEdit = function(editor, draft, text) {
    var edits = editor.movieDebugEdits;
    if (!edits) {
        edits = [];
        editor.movieDebugEdits = edits;
    }
    var edit = edits[draft.debugUnit];
    if (!edit) {
        edit = [draft.tab, draft.tab.text, text];
        edits[draft.debugUnit] = edit;
    }
    edit[2] = text;
    editor.movieDebugEditEpoch = (editor.movieDebugEditEpoch | 0) + 1;
    editor.movieDebugDirty = true;
};


// EN: Shift unchanged suffix lines and find uniquely retained lines inside an edit.
// RU: Сдвинуть неизменный хвост и найти однозначно сохранившиеся строки внутри правки.
remapDesktopDebugLine = function(before, after, line) {
    var start = 0;
    var oldEnd = before.length;
    var newEnd = after.length;
    while (start < oldEnd && start < newEnd && before[start] == after[start]) {
        start = start + 1;
    }
    while (start < oldEnd && start < newEnd && before[oldEnd - 1] == after[newEnd - 1]) {
        oldEnd = oldEnd - 1;
        newEnd = newEnd - 1;
    }
    var target = line;
    if (line > oldEnd) {
        target = line + after.length - before.length;
    } else {
        if (line > start) {
            var found = 0;
            var at = start;
            while (at < newEnd) {
                if (before[line - 1] == after[at]) {
                    if (found) {
                        found = 0;
                        at = newEnd;
                    } else {
                        found = at + 1;
                    }
                }
                at = at + 1;
            }
            target = found || Math.min(line, Math.max(start + 1, newEnd));
        }
    }
    return Math.max(1, Math.min(after.length, target));
};


// EN: Convert a saved scalar position to the same column at its remapped line.
// RU: Перенести сохранённую скалярную позицию в тот же столбец новой строки.
remapDesktopDebugCaret = function(oldText, before, after, scalar) {
    var prefix = oldText.substr(0, oldText.scalarOffset(scalar | 0));
    var rows = prefix.split("\n");
    var column = rows[rows.length - 1];
    var line = _root.remapDesktopDebugLine(before, after, rows.length);
    var at = 0;
    var length = 0;
    while (at + 1 < line) {
        length = length + after[at].scalarCount(0, after[at].length) + 1;
        at = at + 1;
    }
    return length + Math.min(column.scalarCount(0, column.length), after[at].scalarCount(0, after[at].length));
};


// EN: Preserve both selection endpoints, vertical view and horizontal offset.
// RU: Сохранить оба конца выделения и вертикальную и горизонтальную позиции.
remapDesktopDebugVisit = function(position, text, before, after) {
    var mapped = false;
    if (position) {
        mapped = [_root.remapDesktopDebugCaret(text, before, after, position[0]),
            _root.remapDesktopDebugCaret(text, before, after, position[1]),
            _root.remapDesktopDebugLine(before, after, position[2]), position[3]];
    }
    return mapped;
};


// EN: Synchronize breakpoint and reader locations only after a new guest is admitted.
// RU: Синхронизировать точки и позиции исходников только после принятия нового гостя.
syncDesktopDebugEdits = function(editor) {
    var edits = editor.movieDebugEdits;
    var group = editor.movieSourceGroup;
    var saved = _root.saveDesktopDebugVisit(group);
    var at = 0;
    while (at < group.tabs.length) {
        var tab = group.tabs[at];
        var edit = edits[tab[1]];
        if (edit) {
            var before = edit[1].split("\n");
            var after = edit[2].split("\n");
            var index = 0;
            while (index < editor.moviePoints.length) {
                var point = editor.moviePoints[index];
                if (point[0] == tab[1]) {
                    point[1] = _root.remapDesktopDebugLine(before, after, point[1]);
                }
                index = index + 1;
            }
            tab.text = edit[2];
            tab.loaded = true;
            tab.position = _root.remapDesktopDebugVisit(tab.position, edit[1], before, after);
            var visit = 0;
            while (visit < group.history.length) {
                var entry = group.history[visit];
                if (entry[0][0] == tab[0]) {
                    entry[1] = _root.remapDesktopDebugVisit(entry[1], edit[1], before, after);
                }
                visit = visit + 1;
            }
            var active = group.active;
            if (active && active.tab[0] == tab[0] && active.task) {
                active.executionLine = 0;
                active.debugText = edit[2];
                var reset = _root.queueDesktopEditorJob(active, ["syncDebugSource", edit[2], tab.position], false);
            }
        }
        at = at + 1;
    }
    var cleared = _root.desktopDebugStopTab(group, false, 0);
    editor.movieDebugEdits = false;
    editor.movieDebugDirty = false;
};


// EN: Request a new snapshot without dropping the existing paused VM on a build error.
// RU: Запросить новую сборку, сохраняя остановленную VM при ошибке сборки.
restartDesktopEditedMovie = function(editor, resume) {
    if (!editor.movieRestart && editor.movieProject) {
        var restarted = _root.restartDesktopAS3Project(editor, resume);
    }
    if (!editor.movieRestart && !editor.movieProject) {
        var ticket = editor.movieTicket + 1;
        editor.movieTicket = ticket;
        editor.movieRestart = [editor.movieDebugEditEpoch];
        editor.sceneNotice = "Rebuilding edited source";
        var focus = editor.movieDebugFocus;
        var queued = _root.queueDesktopEditorJob(editor, ["movieSnapshot", focus], function(reply) {
            if (!editor.closed && editor.sceneTesting && editor.movieTicket == ticket) {
                if (editor.movieRestart[0] == editor.movieDebugEditEpoch) {
                    var drafts = [];
                    var at = 0;
                    while (at < editor.movieDebugDrafts.length) {
                        var draft = editor.movieDebugDrafts[at];
                        if (!editor.movieDebugEdits[draft[0] * 128 + 1]) {
                            var kept = drafts.push(draft);
                        }
                        at = at + 1;
                    }
                    var built = _root.prepareDesktopSVGGuest(editor, focus, reply, drafts);
                } else {
                    var changed = _root.failDesktopMovieBuild(editor, "Source changed again. Continue to rebuild.");
                }
            }
        });
    }
};


// EN: Keep the old pause and pending changes if a requested rebuild cannot be used.
// RU: Сохранить остановку и ожидающие правки, если новая сборка непригодна.
failDesktopMovieBuild = function(editor, message) {
    if (editor.movieRestart) {
        editor.movieRestart = false;
        editor.sceneNotice = message;
        var shown = _root.updateDesktopFloatingNote(editor.movieWindow, message);
    } else {
        var failed = _root.failDesktopSVGTest(editor, message);
    }
};
