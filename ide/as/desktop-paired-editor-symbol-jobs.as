// Copyright (c) 2026 bhgv
// EN: Publish ordered source indexes and traverse their explicit include graph.
// RU: Публиковать индексы исходников и обходить граф явных включений.


// EN: Retire one generation and stop its outstanding file read or analysis.
// RU: Снять одно поколение и остановить его незавершённое чтение или анализ.
stopDesktopCodeIndex = function(editor) {
    if (!editor.symbolSerial) {
        editor.symbolSerial = 0;
    }
    editor.symbolSerial = editor.symbolSerial + 1;
    if (editor.symbolJob && editor.symbolJob.task) {
        var canceled = editor.symbolJob.task.cancel();
    }
    editor.symbolJob = false;
};


// EN: Merge copied include names into the generation's deduplicated VFS queue.
// RU: Добавить скопированные имена включений в очередь VFS этого поколения без повторов.
addDesktopCodeIncludes = function(job, path, references) {
    var at = 0;
    while (at < references.length && job.admitted < 40) {
        var candidates = _root.desktopCodeIncludePaths(path, references[at], job.language);
        var full = candidates[0];
        if (full.length > 1 && !job.seen[full]) {
            job.seen[full] = true;
            job.admitted = job.admitted + 1;
            var added = job.pending.push(candidates);
        }
        at = at + 1;
    }
};


// EN: Apply only the current generation, then read the next unresolved source.
// RU: Принять только текущее поколение, затем прочитать следующий исходник.
nextDesktopCodeInclude = function(editor, job) {
    if (!editor.closed && editor.symbolSerial == job.id && editor.frame[6] == job.revision && job.pending.length) {
        var paths = job.pending.shift();
        var task = _root.indexDesktopInclude(paths, job.language, job.frontend);
        job.task = task;
        var watched = task.onDone(function(reply) {
            if (!editor.closed && editor.symbolSerial == job.id && editor.frame[6] == job.revision) {
                job.task = false;
                if (reply.status == 0 && reply.value) {
                    var separator = reply.value.indexOf(":");
                    var end = separator + 1 + Number(reply.value.substring(0, separator));
                    var path = reply.value.substring(separator + 1, end);
                    if (!job.indexed[path]) {
                        job.indexed[path] = true;
                        var decoded = _root.desktopCodeDecodeIndex(reply.value.substr(end));
                        var copied = editor.codeIncludes.push([path, decoded[0]]);
                        var queued = _root.addDesktopCodeIncludes(job, path, decoded[1]);
                        var updated = _root.refreshDesktopCodeCompletion(editor, false);
                    }
                }
                var more = _root.nextDesktopCodeInclude(editor, job);
            }
        });
    }
};


// EN: Index each source revision once; scrolling and coloring have their own tickets.
// RU: Индексировать ревизию один раз. У прокрутки и подсветки свои заявки.
updateDesktopCodeIndex = function(editor, ticket, source) {
    var prior = editor.symbolJob;
    var path = editor.path;
    if (!path) {
        path = "/";
    }
    var changed = !prior || prior.revision != ticket.revision || prior.language != ticket.language || prior.path != path;
    if (changed) {
        var stopped = _root.stopDesktopCodeIndex(editor);
        var job = [];
        job.id = editor.symbolSerial;
        job.revision = ticket.revision;
        job.language = ticket.language;
        job.path = path;
        job.frontend = _root.desktopCodeFrontend();
        job.pending = [];
        job.seen = [];
        job.seen[path] = true;
        job.indexed = [];
        job.indexed[path] = true;
        job.admitted = 0;
        editor.symbolJob = job;
        var task = _root.indexDesktopSource(source, job.language, job.frontend);
        job.task = task;
        var watched = task.onDone(function(reply) {
            if (!editor.closed && editor.symbolSerial == job.id && editor.frame[6] == job.revision) {
                job.task = false;
                if (reply.status == 0 && reply.value) {
                    var decoded = _root.desktopCodeDecodeIndex(reply.value);
                    editor.codeTags = decoded[0];
                    editor.codeTagRevision = job.revision;
                    editor.codeIncludes = [];
                    editor.codeRows = false;
                    var rows = _root.paintDesktopCodeShelf(editor);
                    var updated = _root.refreshDesktopCodeCompletion(editor, false);
                    var shown = _root.presentDesktopEditor(editor.pane);
                    var queued = _root.addDesktopCodeIncludes(job, job.path, decoded[1]);
                    var more = _root.nextDesktopCodeInclude(editor, job);
                }
            }
        });
    }
};
