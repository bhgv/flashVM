// Copyright (c) 2026 bhgv
// EN: Dispatch ordered editor input to its sleeping thread.
// RU: Передавать ввод редактора в ожидающий поток с соблюдением порядка.


// EN: Offer one command after its previous publication. A tool-only change
// may pass stroke fitting, while document edits and file operations stay ordered.
// RU: Передать команду после предыдущего ответа. Смена инструмента может
// обойти расчёт мазка. Правки документа и файловые операции сохраняют порядок.
sendDesktopEditorJob = function(editor) {
    if (!desktopQuitPending && !editor.closed && !editor.pending && editor.queue.length && editor.task) {
        var index = 0;
        while (index < editor.queue.length && editor.queue[index].fitting) {
            index = index + 1;
        }
        var next = editor.queue[index];
        if (next && (index == 0 || next.independent)) {
            if (index) {
                editor.pending = editor.queue.splice(index, 1)[0];
            } else {
                editor.pending = editor.queue.shift();
            }
            editor.sequence = editor.sequence + 1;
            var message = editor.pending[0];
            if (message[0] == "paste") {
                // EN/RU: Read clipboard after preceding queued edits / Прочитать буфер после предыдущих правок.
                if (editor.isVector) {
                    message = ["paste", desktopSVGClipboard];
                } else {
                    var text = editor.pending.clipboardText;
                    if (editor.pending.clipboardRevision != editor.clipboardRevision) {
                        text = editor.lastClipboardCopy;
                    }
                    message = ["rows", editor.rows];
                    if (text) {
                        text = text.split("\r\n").join("\n").split("\r").join("\n");
                        message = ["key", 0, false, false, text];
                    }
                }
            } else {
                if (message[0] == "key" && !editor.pending[1]) {
                    var batch = [message];
                    while (editor.queue.length && batch.length < 32 &&
                        editor.queue[0][0][0] == "key" && !editor.queue[0][1]) {
                        var key = editor.queue.shift();
                        var added = batch.push(key[0]);
                    }
                    message = ["keys", batch];
                }
            }
            var counted = message.unshift(editor.sequence);
            var sent = editor.send(message);
        }
    }
};


// EN: Retain a copied command until its worker wakes. Callback stays on the owner.
// RU: Удержать копию команды до пробуждения. Колбэк остаётся у владельца.
queueDesktopEditorJob = function(editor, message, done, independent) {
    if (!desktopQuitPending && !editor.closed && !editor.stopped) {
        if (message[0] == "key") {
            editor.lastSourceKey = getTimer();
        }
        var action = message[0];
        if (editor.pane._desktopCompileMark || editor.pane.sourceNotice) {
            var code = message[1];
            if ((action == "key" && (code == 0 || code == 8 || code == 9 || code == 13 || code == 46 ||
                (message[2] && (code == 89 || code == 90)))) ||
                action == "paste" || action == "complete" || (action == "copy" && message[1])) {
                var dismissed = _root.dismissDesktopEditorDiagnostic(editor);
            }
        }
        var entry = [message, done];
        if (!editor.isVector && action == "copy" && hostInput.reserveClipboardWrite) {
            entry.clipboardTicket = hostInput.reserveClipboardWrite();
        }
        if (!editor.isVector && action == "paste") {
            entry.clipboardRevision = editor.clipboardRevision;
            entry.clipboardText = _root.readDesktopClipboard();
        }
        if (independent) {
            entry.independent = true;
        }
        var queued = editor.queue.push(entry);
        var sent = _root.sendDesktopEditorJob(editor);
    }
};


// EN: Retire an exited editor queue and release any command still waiting for its snapshot.
// RU: Снять очередь завершившегося редактора и освободить команду, ожидающую его снимок.
finishDesktopEditorWorker = function(editor) {
    editor.stopped = true;
    editor.task = false;
    editor.pending = false;
    editor.queue = [];
    var released = _root.stopDesktopEditorSync(editor);
    if (editor.movieDraftRead) {
        var failed = _root.finishDesktopMovieDraftRead(editor, editor.movieDraftRead, false);
    }
};
