// Copyright (c) 2026 bhgv
// EN: Dispatch ordered editor input to its sleeping thread.
// RU: Передавать ввод редактора в ожидающий поток с соблюдением порядка.


// EN: Offer one command when its previous publication has been consumed.
// RU: Передать команду после получения предыдущего ответа.
sendDesktopEditorJob = function(editor) {
    if (!editor.pending * editor.queue.length * !(!editor.task)) {
        editor.pending = editor.queue.shift();
        editor.sequence = editor.sequence + 1;
        var message = editor.pending[0];
        if (!message[0].indexOf("paste")) {
            // EN/RU: Read clipboard after preceding queued edits / Прочитать буфер после предыдущих правок.
            message = ["key", 0, false, false, desktopEditorClipboard];
        } else {
            if (!message[0].indexOf("key") * !editor.pending[1]) {
                var batch = [message];
                while (editor.queue.length * Math.max(0, 32 - batch.length) *
                    !editor.queue[0][0][0].indexOf("key") * !editor.queue[0][1]) {
                    var next = editor.queue.shift();
                    var added = batch.push(next[0]);
                }
                message = ["keys", batch];
            }
        }
        var counted = message.unshift(editor.sequence);
        var sent = editor.send(message);
    }
};


// EN: Retain a copied command until its worker wakes. Callback stays on the owner.
// RU: Удержать копию команды до пробуждения. Колбэк остаётся у владельца.
queueDesktopEditorJob = function(editor, message, done) {
    var queued = editor.queue.push([message, done]);
    var sent = _root.sendDesktopEditorJob(editor);
};
