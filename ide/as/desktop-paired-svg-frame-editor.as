// Copyright (c) 2026 bhgv
// EN: Own the lifecycle of the private, frame-bound AS2 draft.
// RU: Управлять временем жизни частного черновика AS2 выбранного кадра.


// EN: Release the draft's reserved no-op and let later SVG commands run.
// RU: Пропустить зарезервированный пустой запрос черновика и следующие команды SVG.
releaseDesktopFrameEdit = function(editor, draft) {
    var entry = draft.entry;
    if (entry) {
        draft.entry = false;
        entry.fitting = false;
        if (!editor.closed) {
            var ready = _root.sendDesktopEditorJob(editor);
        }
    }
};


// EN: Retire the draft and its pending work. A late reply cannot touch a new panel.
// RU: Закрыть черновик и ожидающие задачи. Поздний ответ не изменит новую панель.
closeDesktopSVGFrameEditor = function(editor) {
    var draft = editor.frameDraft;
    if (draft) {
        var retired = _root.closeDesktopClipWindow(draft);
        if (!editor.closed) {
            var painted = _root.paintDesktopSVGPane(editor);
        }
    }
};


// EN: Feed a copied source to the ordinary editor worker and size its viewport.
// RU: Передать копию исходника штатному потоку и задать размер его вида.
startDesktopFrameEditor = function(editor, draft, source) {
    draft.message = "";
    var started = _root.startDesktopEditorWorker(draft, source, 0, 0);
    var resized = _root.resizeDesktopEditor(draft);
    var drawn = _root.showDesktopFrameEditor(editor);
};


// EN: Once the current canvas gesture ends, freeze the selected frame number
// and load its accepted source in queue order.
// RU: После завершения жеста на листе зафиксировать номер выбранного кадра
// и прочитать его принятый исходник по очереди.
openDesktopSVGFrameEditor = function(editor) {
    if (!!editor.frameDraft * !editor.closed) {
        var raised = _root.focusDesktopClipWindow(editor.frameDraft, true);
    }
    if (!!editor.frame * !editor.closed * !editor.frameDraft * !desktopInkPointer * !desktopSVGContact) {
        var stopped = _root.stopDesktopSVGPlayback(editor);
        var ended = _root.stopDesktopSVGTest(editor);
        var closed = _root.closeDesktopSVGId(editor);
        var draft = [];
        draft.number = editor.frame[9][0];
        draft.debugUnit = draft.number;
        if (editor.frame[9][12]) {
            draft.debugUnit = draft.debugUnit + editor.frame[9][12] * 128;
        }
        draft.slot = 0;
        draft.editor = editor;
        draft.frameBound = true;
        desktopClipWindowSerial = desktopClipWindowSerial + 1;
        draft.windowId = desktopClipWindowSerial;
        draft.title = "Frame " + draft.number + " ActionScript";
        draft.x = 142 + 15 * editor.slot;
        draft.y = 68 + 12 * editor.slot;
        draft.language = "as2";
        draft.focused = true;
        draft.queue = [];
        draft.rows = 0;
        draft.base = 0;
        draft.saved = 0;
        draft.synced = 0;
        draft.message = "Reading frame source";
        editor.frameDraft = draft;
        var ordered = _root.queueDesktopEditorJob(editor, ["readFrameSource", draft.number], function(reply) {
            if (!editor.closed * !draft.closed) {
                draft.original = "";
                if (reply[2]) {
                    draft.original = reply[2];
                    var task = _root.readDesktopFrameText(draft.original,
                        _root.desktopFrameBytes, _root.desktopFrameUTF8Text);
                    draft.check = task;
                    var watched = task.onDone(function(result) {
                        if (!editor.closed * !draft.closed) {
                            draft.check = false;
                            var value = result.value;
                            if (!result.status * !!value * !value.indexOf("k")) {
                                var started = _root.startDesktopFrameEditor(editor, draft, value.substr(1));
                            } else {
                                draft.message = "Could not read the frame source as UTF-8";
                                var drawn = _root.showDesktopFrameEditor(editor);
                            }
                        }
                    });
                } else {
                    var started = _root.startDesktopFrameEditor(editor, draft, "");
                }
            }
        });
        var drawn = _root.showDesktopFrameEditor(editor);
        var focused = _root.focusDesktopClipWindow(draft, true);
    }
};


// EN: Keep the editor open with its original draft on failure and unblock SVG work.
// RU: При отказе сохранить открытый черновик и пропустить команды SVG.
refuseDesktopFrameEdit = function(editor, draft, message) {
    draft.message = message;
    draft.applying = false;
    draft.committing = false;
    var released = _root.releaseDesktopFrameEdit(editor, draft);
    var drawn = _root.showDesktopFrameEditor(editor);
};


// EN: Commit checked bytes at the reserved document position, guarding the
// original source. After acknowledgement, optionally test the new revision.
// RU: Записать проверенные байты в зарезервированной позиции, проверив
// прежний исходник. После подтверждения при необходимости запустить проверку.
commitDesktopFrameEdit = function(editor, draft, code, test) {
    var entry = draft.entry;
    draft.entry = false;
    draft.committing = true;
    entry[0] = ["putFrameSource", draft.number, code, [draft.original]];
    entry[1] = function(reply) {
        if (!editor.closed * !draft.closed) {
            var applied = _root.applyDesktopSVG(editor, reply);
            var error = reply[9][5];
            if (error) {
                var refused = _root.refuseDesktopFrameEdit(editor, draft, error);
            } else {
                editor.sceneNotice = "AS2 applied to frame " + draft.number;
                var closed = _root.closeDesktopSVGFrameEditor(editor);
                if (test) {
                    var tested = _root.testDesktopSVGMovie(editor);
                    var shown = _root.paintDesktopSVGPane(editor);
                }
            }
        }
    };
    entry.fitting = false;
    var ready = _root.sendDesktopEditorJob(editor);
};


// EN: Check a frozen UTF-16 snapshot on a detached task. Neither validation
// nor stale replies alter the accepted script.
// RU: Проверить снимок UTF-16 в отдельной задаче. Проверка и опоздавшие
// ответы не изменяют принятый скрипт.
checkDesktopFrameEdit = function(editor, draft, source, test) {
    var task = _root.checkDesktopFrameText(source, _root.desktopFrameTextBytes,
        _root.desktopCompileFrame);
    draft.check = task;
    var watched = task.onDone(function(result) {
        if (!editor.closed * !draft.closed) {
            draft.check = false;
            var value = result.value;
            if (!result.status * !!value * !value.indexOf("k")) {
                var code = _root.rememberDesktopFrameActions(editor, value);
                var committed = _root.commitDesktopFrameEdit(editor, draft, code, test);
            } else {
                var message = "Frame compiler unavailable";
                if (!result.status * !!value) {
                    message = value.substr(1);
                }
                var refused = _root.refuseDesktopFrameEdit(editor, draft, message);
            }
        }
    });
};


// EN: Reserve a document command before admitting a snapshot of all prior typing.
// RU: Зарезервировать команду документа перед получением снимка всего предыдущего ввода.
applyDesktopSVGFrameEditor = function(editor, test) {
    var draft = editor.frameDraft;
    if (!!draft.frame * !draft.applying * !editor.closed) {
        draft.applying = true;
        draft.message = "Checking AS2";
        var entry = [["view"], false];
        entry.fitting = true;
        draft.entry = entry;
        var ordered = editor.queue.push(entry);
        var frozen = _root.queueDesktopEditorJob(draft, ["snapshot", 8192], function(reply) {
            if (!editor.closed * !draft.closed) {
                if (reply[3]) {
                    var checked = _root.checkDesktopFrameEdit(editor, draft, reply[2], test);
                } else {
                    var refused = _root.refuseDesktopFrameEdit(editor, draft, "AS2 source exceeds 8192 UTF-8 bytes");
                }
            }
        });
        var drawn = _root.showDesktopFrameEditor(editor);
    }
};
