// Copyright (c) 2026 bhgv
// EN: Open and apply a writable source draft from a paused movie.
// RU: Открывать и применять редактируемый исходник остановленного ролика.

desktopDebugEdits = []; // Live editable source windows / открытые окна правки.
desktopDebugWorkspaceJump = false; // Pending workspace editor location / ожидаемая позиция редактора.


// EN: Open the mounted file normally or raise a writable draft for the movie unit.
// RU: Открыть смонтированный файл или поднять редактируемый черновик единицы ролика.
openDesktopDebugSourceEditor = function(reader, line) {
    var group = reader.debugGroup;
    var tab = reader.tab;
    if (group.remote || tab.externalMovie) {
        var local = group.remote && !group.owner.avm1 && desktopDisDraft && desktopDisTasks;
        var entry = local && desktopDisDraft[0] == reader.path;
        desktopDebugWorkspaceJump = [reader.path, line, !!local, !!entry];
        var route = 0;
        if (entry) {
            route = 1;
        }
        var sent = desktopChromeCommands.push([7, route, reader.path]);
    } else {
        var draft = tab.edit;
        if (!draft || draft.closed) {
            var owner = group.owner;
            desktopClipWindowSerial = desktopClipWindowSerial + 1;
            draft = [];
            draft.debugEdit = true;
            draft.tab = tab;
            draft.editor = owner;
            draft.debugUnit = reader.debugUnit;
            draft.number = "edit" + desktopClipWindowSerial;
            draft.slot = 128 + desktopClipWindowSerial;
            draft.windowId = desktopClipWindowSerial;
            draft.title = reader.path;
            draft.path = reader.path;
            draft.language = reader.language;
            draft.worldPosition = true;
            draft.width = reader.width;
            draft.height = reader.height;
            var position = _root.placeNewDesktopFloating(reader.pane, 94, 56, draft.width, draft.height);
            draft.x = position[0];
            draft.y = position[1];
            draft.queue = [];
            draft.message = "Reading editable source";
            tab.edit = draft;
            var kept = desktopDebugEdits.push(draft);
            var bound = _root.bindDesktopClipWindow(draft, desktopFrontWidth, desktopFrontHeight);
            var loaded = _root.loadDesktopDebugEdit(draft);
        }
        draft.requestedLine = line;
        var raised = _root.focusDesktopClipWindow(draft, true);
        if (draft.task) {
            var moved = _root.centerDesktopSourceLine(draft, line);
        }
    }
};


// EN: Center a one-based line and put the caret on it using the usual editor worker.
// RU: Центрировать строку от единицы и поставить на неё каретку штатным потоком.
centerDesktopSourceLine = function(editor, line) {
    var queued = _root.queueDesktopEditorJob(editor, ["centerLine", line], false);
};


// EN: Read current document bytes in order, then initialize the normal text worker.
// RU: Прочитать актуальные байты документа по очереди и запустить штатный текстовый поток.
loadDesktopDebugEdit = function(draft) {
    var queued = _root.queueDesktopEditorJob(draft.editor, ["readDebugSource", draft.debugUnit], function(reply) {
        if (!draft.closed) {
            draft.original = reply[2];
            draft.sourceIdentity = reply[4];
            if (reply[3]) {
                var job = _root.readDesktopFrameText(draft.original, _root.desktopFrameBytes, _root.desktopFrameUTF8Text);
                draft.check = job;
                var watched = job.onDone(function(result) {
                    if (!draft.closed) {
                        draft.check = false;
                        var value = result.value;
                        if (!result.status && value && value.indexOf("k") == 0) {
                            draft.message = "";
                            var started = _root.startDesktopEditorWorker(draft, value.substr(1), 0, 0);
                            var resized = _root.resizeDesktopEditor(draft);
                            var moved = _root.centerDesktopSourceLine(draft, draft.requestedLine);
                        } else {
                            var failed = _root.finishDesktopDebugEdit(draft, "Cannot decode this source");
                        }
                    }
                });
            } else {
                var failed = _root.finishDesktopDebugEdit(draft, "The scene no longer owns this source");
            }
        }
    });
};


// EN: Discard an uncommitted draft without altering the accepted document.
// RU: Снять несохранённый черновик, не меняя принятый документ.
closeDesktopDebugEdit = function(draft) {
    if (draft && !draft.closed && !draft.committing) {
        var list = desktopDebugEdits;
        var index = 0;
        while (index < list.length && list[index] != draft) {
            index = index + 1;
        }
        var removed = list.splice(index, 1);
        draft.tab.edit = false;
        var closed = _root.closeDesktopClipWindow(draft);
    }
};


// EN: Rebind editable source windows after the desktop replaces its floating layer.
// RU: Перепривязать окна правки при замене плавающего слоя рабочего стола.
bindDesktopDebugEdits = function(width, height) {
    var at = 0;
    while (at < desktopDebugEdits.length) {
        var draft = desktopDebugEdits[at];
        var bound = _root.bindDesktopClipWindow(draft, width, height);
        at = at + 1;
    }
};



// EN: Retire all source drafts owned by the closing document.
// RU: Закрыть все черновики исходников закрываемого документа.
retireDesktopDebugEdits = function(editor) {
    var at = desktopDebugEdits.length - 1;
    while (at >= 0) {
        var draft = desktopDebugEdits[at];
        if (draft.editor == editor) {
            draft.committing = false;
            var closed = _root.closeDesktopDebugEdit(draft);
        }
        at = at - 1;
    }
};
