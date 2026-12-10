// Copyright (c) 2026 bhgv
// EN: Transfer one frozen editor buffer through the workspace source channel.
// RU: Передавать зафиксированный буфер редактора по каналу исходников проекта.


// EN: Wait for the next immutable fragment of a frozen buffer, or submit its
// completed snapshot to the independent transport. New input can continue.
// RU: Запросить следующую часть фиксированного буфера либо передать готовый
// снимок отдельному транспорту. Новый ввод может продолжаться.
collectDesktopEditorSnapshot = function(job) {
    var editor = job.editor;
    var batch = job.batch;
    if (job.offset < job.header[2] && !job.selection) {
        var part = _root.queueDesktopEditorJob(editor, ["part", job.offset], function(result) {
            if (desktopEditorBarrier == batch && batch.job == job) {
                var copied = job.parts.push(result[2]);
                job.offset = result[3];
                var more = _root.collectDesktopEditorSnapshot(job);
            }
        });
    } else {
        var opcode = "s";
        if (job.selection) {
            opcode = "p";
        }
        job.reading = false;
        var sent = _root.queueDesktopEditorExchange(editor, opcode, job.parts, job.header[3], job.header[4],
            function(result) {
                if (desktopEditorBarrier == batch && batch.job == job) {
                    if (!result.status && result.value && result.value.indexOf("k") == 0) {
                        editor.base = ("0x" + result.value.substr(1, 8)) * 1;
                        editor.saved = ("0x" + result.value.substr(9, 8)) * 1;
                        editor.synced = job.header[5];
                        if (editor.isVector) {
                            var shown = _root.queueDesktopEditorJob(editor, ["view"], false);
                        }
                        var more = _root.continueDesktopEditorSync(batch);
                    } else {
                        var failed = _root.failDesktopEditorSync(batch, editor);
                    }
                }
            });
    }
};
