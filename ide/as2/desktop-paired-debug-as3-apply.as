// Copyright (c) 2026 bhgv
// EN: Rebuild a paused native AS3 project from applied editor snapshots.
// RU: Пересобирать остановленный проект AS3 из принятых снимков редактора.


// EN: Open the paused project's exact text or the draft already applied to that file.
// RU: Открыть точный текст проекта либо ранее применённую правку файла.
loadDesktopAS3DebugEdit = function(draft) {
    var editor = draft.editor;
    var prior = editor.movieDebugEdits[draft.debugUnit];
    var text = draft.tab.text;
    if (prior) {
        text = prior[2];
    }
    var started = _root.startDesktopDebugEditBuffer(draft, text);
};


// EN: Save a revision for the next execution command. The displayed guest stays paused.
// RU: Запомнить ревизию до команды исполнения. Текущий ролик остаётся остановленным.
stageDesktopAS3Edit = function(draft) {
    var queued = _root.queueDesktopEditorJob(draft, ["snapshot", 65536], function(reply) {
        if (!draft.closed) {
            var message = "AS3 source exceeds 64 KiB";
            if (reply[3]) {
                var text = reply[2];
                var saved = _root.recordDesktopDebugEdit(draft.editor, draft, text);
                message = "Applied. Continue or Step to rebuild.";
            }
            var shown = _root.finishDesktopDebugEdit(draft, message);
        }
    });
};


// EN: Keep the latest accepted snapshot for each path across multiple replacements.
// RU: Хранить последний принятый снимок каждого пути после нескольких замен.
desktopAS3Revisions = function(editor) {
    var sources = editor.movieAppliedSources.slice(0);
    var paths = editor.movieSourcePaths;
    var unit = 1;
    while (unit < paths.length) {
        var edit = editor.movieDebugEdits[unit];
        if (edit) {
            var path = paths[unit];
            var at = 0;
            while (at < sources.length && sources[at][0] != path) {
                at = at + 1;
            }
            sources[at] = [path, edit[2]];
        }
        unit = unit + 1;
    }
    return sources;
};


// EN: Split a counted request for the named source channel at UTF-16 boundaries.
// RU: Разделить запрос к именованному каналу по границам символов UTF-16.
desktopAS3BuildParts = function(revisions) {
    var record = "";
    var at = 0;
    while (at < revisions.length) {
        var row = revisions[at];
        var text = row[1];
        record = record + text.scalarCount(0, text.length) + " " + row[0] + "\n" + text;
        at = at + 1;
    }
    var parts = [];
    var offset = 0;
    while (offset < record.length) {
        var end = Math.min(record.length, offset + 2048);
        var next = record.charCodeAt(end);
        if (next >= 56320 && next <= 57343) {
            end = end - 1;
        }
        var added = parts.push(record.substring(offset, end));
        offset = end;
    }
    return parts;
};


// EN: Keep the old source unit numbers until edits and positions have been remapped.
// RU: Сохранять прежние номера исходников до переноса правок и позиций.
remapDesktopAS3Units = function(editor) {
    var paths = editor.movieSourcePaths;
    var previous = editor.moviePendingPaths;
    var units = [];
    var unit = 1;
    while (unit < paths.length) {
        units["path:" + paths[unit]] = unit;
        unit = unit + 1;
    }
    var points = [];
    var at = 0;
    while (at < editor.moviePoints.length) {
        var point = editor.moviePoints[at];
        var moved = units["path:" + previous[point[0]]];
        if (moved) {
            point[0] = moved;
            var kept = points.push(point);
        }
        at = at + 1;
    }
    editor.moviePoints = points;
    var group = editor.movieSourceGroup;
    at = 0;
    while (at < group.tabs.length) {
        var tab = group.tabs[at];
        tab[1] = units["path:" + tab[2]] || 0;
        if (tab.edit) {
            tab.edit.debugUnit = tab[1];
        }
        at = at + 1;
    }
    if (group.active) {
        group.active.debugUnit = group.active.tab[1];
    }
    editor.moviePendingPaths = false;
};


// EN: Request a new checked pair while retaining the exact old guest and source group.
// RU: Запросить новую пару, сохраняя прежний ролик и его группу исходников.
restartDesktopAS3Project = function(editor, resume) {
    var restart = [editor.movieDebugEditEpoch, resume];
    editor.movieRestart = restart;
    var revisions = _root.desktopAS3Revisions(editor);
    var parts = _root.desktopAS3BuildParts(revisions);
    var header = "m" + editor.movieProject + "00000000000000000000000000000000" +
        _root.desktopEditorWord(parts.length);
    var done = function(result) {
        if (desktopProgramMovie == editor && editor.sceneTesting && editor.movieRestart == restart) {
            var reply = result.value;
            if (restart[0] != editor.movieDebugEditEpoch) {
                var changed = _root.failDesktopMovieBuild(editor, "Source changed again. Continue to rebuild.");
            } else {
                var pair = reply.substr(41).split("\n");
                if (!result.status && reply.indexOf("k") == 0 && pair.length == 2) {
                    var fields = editor.movieLaunchFields;
                    var previous = editor.sceneMovie;
                    editor.moviePendingPaths = editor.movieSourcePaths;
                    var manifest = _root.desktopABCProjectSources(editor, pair[0], fields[1]);
                    editor.movieContinueRebuild = restart[1];
                    var opened = _root.launchDesktopSVGGuest(editor, pair[1] + "\n" + pair[0] + "\n\n" + manifest);
                    if (editor.sceneMovie != previous) {
                        editor.movieAppliedSources = revisions;
                        fields[2] = pair[0];
                        fields[3] = pair[1];
                    } else {
                        editor.movieSourcePaths = editor.moviePendingPaths;
                        editor.moviePendingPaths = false;
                        editor.movieContinueRebuild = false;
                    }
                } else {
                    var message = "Could not rebuild the AS3 project.";
                    if (reply.indexOf("!") == 0) {
                        message = reply.substr(1);
                    }
                    var failed = _root.failDesktopMovieBuild(editor, message);
                }
            }
        }
    };
    var submitted = desktopEditorExchanges.push([header, parts, done]);
    var started = _root.sendDesktopEditorExchange();
};
