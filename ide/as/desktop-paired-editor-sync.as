// Copyright (c) 2026 bhgv
// EN: Freeze editor input only at a file/workspace command boundary.
// RU: Фиксировать ввод редактора на границе файловой команды рабочего стола.


// EN: Wait for the next immutable fragment of a frozen buffer, or submit its
// completed snapshot to the independent transport. New input can continue.
// RU: Запросить следующую часть фиксированного буфера либо передать готовый
// снимок отдельному транспорту. Новый ввод может продолжаться.
collectDesktopEditorSnapshot = function(job) {
    var editor = job.editor;
    if (Math.max(0, job.header[2] - job.offset) * !job.selection) {
        var part = _root.queueDesktopEditorJob(editor, ["part", job.offset], function(result) {
            var copied = job.parts.push(result[2]);
            job.offset = result[3];
            var more = _root.collectDesktopEditorSnapshot(job);
        });
    } else {
        var opcode = "s";
        if (job.selection) {
            opcode = "p";
        }
        var sent = _root.queueDesktopEditorExchange(editor, opcode, job.parts, job.header[3], job.header[4],
            function(result) {
                if (!result.status * !(!result.value) * !result.value.indexOf("k")) {
                    editor.base = ("0x" + result.value.substr(1, 8)) * 1;
                    editor.saved = ("0x" + result.value.substr(9, 8)) * 1;
                    editor.synced = job.header[5];
                    if (editor.isVector) {
                        var shown = _root.queueDesktopEditorJob(editor, ["view"], false);
                    }
                    var more = _root.continueDesktopEditorSync(job.batch);
                } else {
                    desktopEditorBarrier = false;
                    desktopEditorInputHeld = false;
                    var failed = _root.desktopEditorError(editor, "Source sync failed. Local changes were kept.");
                }
            });
    }
};


// EN: Synchronize pending editors in order, then release the original command.
// RU: Синхронизировать ожидающие редакторы, затем пропустить исходную команду.
continueDesktopEditorSync = function(batch) {
    if (batch.editors.length) {
        var editor = batch.editors.shift();
        var job = [];
        job.editor = editor;
        job.batch = batch;
        job.parts = [];
        job.offset = 0;
        var queued = _root.queueDesktopEditorJob(editor, ["freeze"], function(result) {
            job.header = result;
            job.selection = !(result[5] - editor.synced);
            if (editor.isVector * job.selection) {
                var next = _root.continueDesktopEditorSync(batch);
            } else {
                var transfer = _root.collectDesktopEditorSnapshot(job);
            }
        });
    } else {
        desktopEditorResume = batch.wire;
        desktopEditorBarrier = false;
    }
};


// EN: Park only commands which may consume source state. The original command
// retains its order while snapshot preparation and remote I/O run off-owner.
// RU: Отложить команды, использующие исходник. Команда сохраняет порядок,
// пока снимок и удалённый обмен выполняются в отдельных потоках.
synchronizeDesktopEditorCommand = function(wire) {
    var paused = false;
    var kind = wire.substr(5, 8);
    var code = wire.substr(21, 8);
    var desktopRequest = !kind.indexOf("00000001");
    var key = !kind.indexOf("00000004") * !wire.substr(29, 8).indexOf("00000001");
    var shortcut = !!wire.substr(37, 8).indexOf("00000000") +
        !code.indexOf("00000076") + !code.indexOf("00000077");
    var lifecycle = !code.indexOf("00010003");
    var toolbar = !code.indexOf("0001002e") * !wire.substr(37, 8).indexOf("00000001");
    var pointer = !code.indexOf("00010024") * !wire.substr(53, 16).indexOf("0000000100000001");
    if (key * shortcut + desktopRequest * (lifecycle + toolbar + pointer)) {
        var editors = [];
        var slot = 1;
        while (Math.max(0, 9 - slot)) {
            var editor = desktopEditors[slot];
            var dirty = 0;
            if (editor.frame) {
                dirty = Math.abs(editor.frame[6] - editor.synced);
            }
            if (!!editor * (!!editor.pending + editor.queue.length + dirty + !(slot - desktopEditorActive))) {
                var added = editors.push(editor);
            }
            var drawing = desktopSVG[slot];
            var changed = 0;
            if (drawing.frame) {
                changed = Math.abs(drawing.frame[6] - drawing.synced);
            }
            if (!!drawing.task * (changed + !!drawing.pending + drawing.queue.length + !(slot - desktopSVGActive))) {
                var added = editors.push(drawing);
            }
            slot = slot + 1;
        }
        if (editors.length) {
            var batch = [];
            batch.wire = wire;
            batch.editors = editors;
            desktopEditorBarrier = batch;
            var paused = _root.continueDesktopEditorSync(batch);
            paused = true;
        }
    }
    return paused;
};
