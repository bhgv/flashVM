// Copyright (c) 2026 bhgv
// EN: Debounce syntax work and copy an immutable revision out of the input worker.
// RU: Отложить синтаксический разбор и скопировать снимок из потока ввода.


// EN: Cancel pending work on editor retirement or substitution. Copied replies expire with the ticket.
// RU: Отменить ожидание и работу при замене редактора. Старые ответы теряют силу по билету.
stopDesktopEditorAnalysis = function(editor) {
    if (!editor.analysisSerial) {
        editor.analysisSerial = 0;
    }
    editor.analysisSerial = editor.analysisSerial + 1;
    editor.analysisTicket = false;
    if (editor.analysisTimer) {
        var cleared = clearTimeout(editor.analysisTimer);
        editor.analysisTimer = false;
    }
    if (editor.analysisTask) {
        var stopped = editor.analysisTask.cancel();
        editor.analysisTask = false;
    }
};


// EN: Color only the requested viewport. Prefix scanning recovers incoming lexical state.
// RU: Раскрасить запрошенный фрагмент, восстановив лексическое состояние по префиксу.
asinc function colorDesktopEditor(request, helpers) {
    var makeModel = helpers[0];
    var setScalars = helpers[1];
    var setCoordinates = helpers[2];
    var makeColors = helpers[3];
    var model = makeModel(request[0], 0, 0);
    var scalars = setScalars(model);
    var coordinates = setCoordinates(model);
    var colors = makeColors(model, request[1], helpers[4]);
    return colors(request[2], request[3]);
}


// EN: Run the analysis against this ticket's immutable source and painted range.
// RU: Запустить анализ по неизменяемому исходнику и видимому диапазону заявки.
runDesktopEditorAnalysis = function(editor, ticket, source) {
    var indexed = _root.updateDesktopCodeIndex(editor, ticket, source);
    var task = _root.colorDesktopEditor([source, ticket.language, ticket.first, ticket.text],
        [_root.makeDesktopEditorModel, _root.setDesktopEditorScalars, _root.setDesktopEditorCoordinates,
            _root.makeDesktopEditorColors, _root.desktopEditorToken]);
    editor.analysisTask = task;
    var listened = task.onDone(function(result) {
        if (!editor.closed && editor.analysisSerial == ticket.id) {
            editor.analysisTask = false;
            if (!result.status) {
                var waiting = _root.waitDesktopEditorAnalysis(editor, ticket, 180, function() {
                    editor.frame[4] = result.value;
                    var updated = _root.paintDesktopEditor(editor);
                    var shown = _root.presentDesktopEditor(editor.pane);
                });
            }
        }
    });
};


// EN: Request successive bounded fragments only while the same revision is wanted.
// RU: Запрашивать ограниченные фрагменты, пока требуется именно эта ревизия.
collectDesktopEditorAnalysis = function(editor, ticket, parts, offset, length) {
    if (offset < length) {
        var queued = _root.queueDesktopEditorJob(editor, ["analysisPart", offset], function(reply) {
            if (!editor.closed && editor.analysisSerial == ticket.id && reply[3] > offset) {
                var appended = parts.push(reply[2]);
                var more = _root.collectDesktopEditorAnalysis(editor, ticket, parts, reply[3], length);
            }
        });
    } else {
        var source = parts.join("");
        editor.analysisSource = [ticket.revision, source];
        var analyzed = _root.runDesktopEditorAnalysis(editor, ticket, source);
    }
};


// EN: Run apply for the editor ticket after quiet milliseconds without input.
// RU: Выполнить apply для заявки редактора через quiet миллисекунд после ввода.
waitDesktopEditorAnalysis = function(editor, ticket, quiet, apply) {
    var elapsed = quiet;
    if (editor.lastSourceKey) {
        elapsed = getTimer() - editor.lastSourceKey;
    }
    if (desktopQuitPending) {
        elapsed = 0;
    }
    if (!editor.closed && editor.analysisSerial == ticket.id) {
        if (elapsed < quiet) {
            editor.analysisTimer = setTimeout(function() {
                editor.analysisTimer = false;
                var waiting = _root.waitDesktopEditorAnalysis(editor, ticket, quiet, apply);
            }, quiet - elapsed);
        } else {
            var ran = apply();
        }
    }
};


// EN: Publish plain editing first, then request analysis after input settles.
// RU: Сразу показать правку, а после паузы ввода запросить разбор.
scheduleDesktopEditorAnalysis = function(editor) {
    var frame = editor.frame;
    var prior = editor.analysisTicket;
    var changed = false;
    if (frame && editor.language) {
        changed = !prior;
        if (prior) {
            changed = prior.revision != frame[6] || prior.first != frame[5][0] ||
                prior.text != frame[2] || prior.language != editor.language || prior.path != editor.path;
        }
    }
    if (changed) {
        var stopped = _root.stopDesktopEditorAnalysis(editor);
        var ticket = [];
        ticket.id = editor.analysisSerial;
        ticket.language = editor.language;
        ticket.path = editor.path;
        ticket.revision = frame[6];
        ticket.first = frame[5][0];
        ticket.text = frame[2];
        editor.analysisTicket = ticket;
        editor.analysisTimer = setTimeout(function() {
            editor.analysisTimer = false;
            var cached = editor.analysisSource && editor.analysisSource[0] == ticket.revision;
            // EN: Give edits and subsequent navigation priority over copying a new revision.
            // RU: Дать правкам и последующей навигации приоритет перед копированием ревизии.
            var quiet = 750;
            if (cached) {
                quiet = 180;
            }
            var waiting = _root.waitDesktopEditorAnalysis(editor, ticket, quiet, function() {
                if (cached) {
                    var analyzed = _root.runDesktopEditorAnalysis(editor, ticket, editor.analysisSource[1]);
                } else {
                    var queued = _root.queueDesktopEditorJob(editor, ["analysis"], function(reply) {
                        if (!editor.closed && editor.analysisSerial == ticket.id && ticket.revision == reply[3]) {
                            var copied = _root.collectDesktopEditorAnalysis(editor, ticket, [], 0, reply[2]);
                        }
                    });
                }
            });
        }, 95);
    }
};
