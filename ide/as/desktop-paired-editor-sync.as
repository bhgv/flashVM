// Copyright (c) 2026 bhgv
// EN: Freeze editor input only at a file/workspace command boundary.
// RU: Фиксировать ввод редактора на границе файловой команды рабочего стола.


// EN: Finish a failed source wait. A close can ask for discard through the
// ordinary confirmation even if a local revision could not be uploaded.
// RU: Завершить ожидание при сбое. Закрытие запрашивает штатное подтверждение
// сброса, даже если локальная ревизия не передалась.
failDesktopEditorSync = function(batch, editor) {
    if (batch.closing) {
        batch.unflushed = true;
        var next = _root.continueDesktopEditorSync(batch);
    } else {
        desktopEditorBarrier = false;
        desktopEditorInputHeld = false;
        if (batch.failed) {
            var failed = batch.failed();
        } else {
            var shown = _root.desktopEditorError(editor, "Source sync failed. Local changes were kept.");
        }
    }
};


// EN: Release a batch waiting for this editor's private snapshot. A snapshot
// already copied to the transport can finish after the worker exits.
// RU: Снять ожидание снимка этого редактора. Уже скопированный в транспорт
// снимок может передаться после остановки потока.
stopDesktopEditorSync = function(editor) {
    var batch = desktopEditorBarrier;
    if (batch && batch.job.reading && batch.job.editor == editor) {
        var failed = _root.failDesktopEditorSync(batch, editor);
    }
};


// EN: Synchronize pending editors in order, then release the original command.
// RU: Синхронизировать ожидающие редакторы, затем пропустить исходную команду.
continueDesktopEditorSync = function(batch) {
    batch.job = false;
    if (batch.editors.length) {
        var editor = batch.editors.shift();
        if (editor.task && !editor.closed) {
            var job = [];
            job.editor = editor;
            job.batch = batch;
            job.parts = [];
            job.offset = 0;
            job.reading = true;
            batch.job = job;
            var freeze = batch.freeze || "freeze";
            if (batch.applyEditor && batch.applyEditor != editor) {
                freeze = "freeze";
            }
            var queued = _root.queueDesktopEditorJob(editor, [freeze], function(result) {
                if (desktopEditorBarrier == batch && batch.job == job) {
                    job.header = result;
                    job.selection = result[5] == editor.synced;
                    if (editor.isVector && job.selection) {
                        var next = _root.continueDesktopEditorSync(batch);
                    } else {
                        var transfer = _root.collectDesktopEditorSnapshot(job);
                    }
                }
            });
        } else {
            var failed = _root.failDesktopEditorSync(batch, editor);
        }
    } else {
        if (batch.done) {
            var done = batch.done();
        } else {
            desktopEditorResume = batch.wire;
            if (batch.unflushed) {
                // EN: Key events must keep their ID zero. Use their spare second argument.
                // RU: ID клавиш всегда ноль. Используем свободный второй аргумент.
                var field = 13;
                if (batch.wire.substr(5, 8) == "00000004") {
                    field = 45;
                }
                desktopEditorResume = batch.wire.substr(0, field) + "00000002" + batch.wire.substr(field + 8);
            }
            desktopEditorBarrier = false;
        }
    }
};


// EN: Keep the Apply owner first and synchronize pending named Limbo includes in the same batch.
// RU: Первым передать редактор Apply и вместе с ним синхронизировать ожидающие буферы Limbo.
workspaceDesktopEditorOwners = function(editor) {
    var pending = _root.pendingDesktopEditorOwners(0);
    var owners = [editor];
    var at = 0;
    while (at < pending.length) {
        var item = pending[at];
        if (item != editor && item.language == "limbo" && item.path) {
            var stored = owners.push(item);
        }
        at = at + 1;
    }
    return owners;
};


// EN: Collect the live owners with local work pending at the command boundary.
// RU: Собрать владельцев документов с незавершёнными локальными правками.
pendingDesktopEditorOwners = function(target) {
    var editors = [];
    var slot = 1;
    while (slot < 9) {
        var editor = desktopEditors[slot];
        var dirty = 0;
        if (editor.frame) {
            dirty = Math.abs(editor.frame[6] - editor.synced);
        }
        var included = !target || slot == target;
        if (included && editor && (editor.pending || editor.queue.length || dirty)) {
            var added = editors.push(editor);
        }
        var drawing = desktopSVG[slot];
        var changed = 0;
        if (drawing.frame) {
            changed = Math.abs(drawing.frame[6] - drawing.synced);
        }
        if (included && drawing && (changed || drawing.pending || drawing.queue.length)) {
            var added = editors.push(drawing);
        }
        slot = slot + 1;
    }
    return editors;
};


// EN: Park only commands which may consume source state. The original command
// retains its order while snapshot preparation and remote I/O run off-owner.
// RU: Отложить команды, использующие исходник. Команда сохраняет порядок,
// пока снимок и удалённый обмен выполняются в отдельных потоках.
synchronizeDesktopEditorCommand = function(wire) {
    var paused = false;
    var kind = wire.substr(5, 8);
    var code = wire.substr(21, 8);
    var keyCode = ("0x" + code) * 1;
    var desktopRequest = kind == "00000001";
    var key = kind == "00000004" && wire.substr(29, 8) == "00000001";
    var build = keyCode == 118 || keyCode == 119;
    var sourceKeys = ",79,83,87,";
    var shortcut = build || (wire.substr(37, 8) != "00000000" &&
        sourceKeys.indexOf("," + keyCode + ",") >= 0);
    var lifecycle = code == "00010003";
    var action = ("0x" + wire.substr(45, 8)) * 1;
    var sourceActions = ",1,2,3,7,8,27,32,33,34,35,47,62,63,64,";
    var toolbar = code == "0001002e" && wire.substr(37, 8) == "00000001" &&
        sourceActions.indexOf("," + action + ",") >= 0;
    var hit = ("0x" + wire.substr(69, 8)) * 1;
    var pointer = code == "00010024" && wire.substr(53, 16) == "0000000100000001" && hit >= 30 && hit <= 37;
    if ((key && shortcut) || (desktopRequest && (lifecycle || toolbar || pointer))) {
        var target = desktopEditorActive + desktopSVGActive;
        if (toolbar && wire.substr(53)) {
            var name = wire.substr(53);
            target = name * 1;
            if (name.length == 16) {
                target = ("0x" + name.substr(0, 8)) * 1;
            }
        }
        if (pointer) {
            target = hit - 29;
        }
        var language = desktopEditors[target].language;
        var workspaceBuild = (language == "limbo" || language == "as3") &&
            (action == 62 || action == 63 || action == 64);
        if ((desktopRequest && (lifecycle || (toolbar && (action == 3 || action == 7 || action == 47 ||
            workspaceBuild)))) || (key && build)) {
            target = 0;
        }
        var editors = _root.pendingDesktopEditorOwners(target);
        var closing = (key && shortcut && keyCode == 87) ||
            (desktopRequest && (lifecycle || pointer || (toolbar && (action == 7 || action == 8))));
        var retiring = closing || (toolbar && action == 47);
        if (retiring) {
            paused = _root.guardDesktopClipRetirement(target, wire);
        }
        if (!paused && editors.length) {
            var batch = [];
            batch.wire = wire;
            batch.editors = editors;
            batch.closing = closing;
            desktopEditorBarrier = batch;
            var paused = _root.continueDesktopEditorSync(batch);
            paused = true;
        }
    }
    return paused;
};
