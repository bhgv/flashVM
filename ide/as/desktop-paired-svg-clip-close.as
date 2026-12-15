// Copyright (c) 2026 bhgv
// EN: Protect source revisions before closing a MovieClip editor or its owner.
// RU: Защищать версии исходника при закрытии окна кода или его владельца.


// EN: Close this exact draft, then continue its admitted workspace operation.
// RU: Закрыть данный черновик и продолжить принятую команду рабочего стола.
completeDesktopClipClose = function(draft) {
    var done = draft.closeRequest[0];
    draft.closeRequest = false;
    var retired = _root.closeDesktopClipWindow(draft);
    if (done) {
        var continued = done();
    }
};


// EN: Compare the worker's latest revision after every earlier keystroke.
// RU: Сравнить последнюю версию потока после всех предыдущих нажатий.
checkDesktopClipClose = function(draft) {
    if (!draft.task) {
        var closed = _root.completeDesktopClipClose(draft);
    } else {
        var checked = _root.queueDesktopEditorJob(draft, ["view"], function(reply) {
            if (!draft.closed * !!draft.closeRequest) {
                draft.frame = reply;
                if (reply[6] - draft.synced) {
                    draft.confirmClose = true;
                    draft.message = "Unapplied MovieClip code";
                    var raised = _root.focusDesktopClipWindow(draft);
                    var shown = _root.showDesktopClipSource(draft);
                } else {
                    var closed = _root.completeDesktopClipClose(draft);
                }
            }
        });
    }
};


// EN: Request close, optionally resuming or cancelling a library or workspace command.
// RU: Запросить закрытие с необязательным продолжением или отменой команды.
requestDesktopClipClose = function(draft, done, rejected) {
    if (!!draft * !draft.closed) {
        if (!draft.closeRequest) {
            draft.closeRequest = [done, rejected];
            var raised = _root.focusDesktopClipWindow(draft);
            if (!draft.applying) {
                var checked = _root.checkDesktopClipClose(draft);
            }
        } else {
            var raised = _root.focusDesktopClipWindow(draft);
        }
    }
};


// EN: Resolve explicit Apply, Discard or Keep Editing in the source window.
// RU: Выполнить явный выбор применения, сброса или продолжения ввода.
chooseDesktopClipClose = function(draft, choice) {
    if (draft.confirmClose * !draft.applying) {
        if (!(choice - 6) * !draft.detached) {
            draft.applyingClose = true;
            var applied = _root.applyDesktopClipSource(draft, false);
        }
        if (!(choice - 7)) {
            var closed = _root.completeDesktopClipClose(draft);
        }
        if (!(choice - 8)) {
            var rejected = draft.closeRequest[1];
            draft.closeRequest = false;
            draft.confirmClose = false;
            draft.message = "";
            if (draft.detached) {
                draft.message = "MovieClip was removed. Undo or copy the draft.";
            }
            var shown = _root.showDesktopClipSource(draft);
            if (rejected) {
                var cancelled = rejected();
            }
        }
    }
};


// EN: Include acknowledged edits, pending input and a frozen source being applied.
// RU: Учесть подтверждённые правки, ожидающий ввод и применяемый снимок кода.
dirtyDesktopClipDraft = function(draft) {
    return !!draft * (!!draft.pending + draft.queue.length + !!draft.applying +
        !!draft.frame * !!(draft.frame[6] - draft.synced));
};


// EN: Hold a document-close action until all its unapplied drafts are handled.
// RU: Удержать команду закрытия документа до решения по всем его черновикам.
continueDesktopClipRetirement = function(batch) {
    var draft = false;
    while (!draft * !!batch.drafts.length) {
        var next = batch.drafts.shift();
        if (!next.closed) {
            draft = next;
        }
    }
    if (draft) {
        var waiting = _root.requestDesktopClipClose(draft, function() {
            var more = _root.continueDesktopClipRetirement(batch);
        }, function() {
            desktopClipRetirement = false;
            desktopEditorInputHeld = false;
        });
    } else {
        desktopClipRetirement = false;
        desktopClipRetireWire = batch.wire;
    }
};


// EN: Detect local work ahead of a close; draft typing never traverses DisVM.
// RU: Найти локальные правки перед закрытием. Ввод черновика не проходит через DisVM.
guardDesktopClipRetirement = function(target, wire) {
    var drafts = [];
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        if (!target + !(slot - target)) {
            var editor = desktopSVG[slot];
            var at = 1;
            while (Math.max(0, editor.clipDrafts.length - at)) {
                var draft = editor.clipDrafts[at];
                if (_root.dirtyDesktopClipDraft(draft)) {
                    var retained = drafts.push(draft);
                }
                at = at + 1;
            }
        }
        slot = slot + 1;
    }
    var held = !!drafts.length;
    if (held && !desktopClipRetirement) {
        var batch = [];
        batch.wire = wire;
        batch.drafts = drafts;
        desktopClipRetirement = batch;
        var next = _root.continueDesktopClipRetirement(batch);
    }
    return held;
};
