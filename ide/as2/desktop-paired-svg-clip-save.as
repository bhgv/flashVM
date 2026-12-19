// Copyright (c) 2026 bhgv
// EN: Validate and commit an exact clip source draft in SVG revision order.
// RU: Проверять и сохранять черновик MovieClip в порядке ревизий SVG.


// EN: Return a diagnostic to this draft and release its outstanding document fence.
// RU: Вернуть диагностику черновику и освободить ожидающую команду документа.
finishDesktopClipApply = function(draft, message) {
    draft.message = message;
    draft.applying = false;
    draft.committing = false;
    draft.applyingClose = false;
    var released = _root.releaseDesktopFrameEdit(draft.editor, draft);
    var shown = _root.showDesktopClipSource(draft);
    if (!!draft.closeRequest * !draft.confirmClose) {
        var checked = _root.checkDesktopClipClose(draft);
    }
};


// EN: Submit the checked bytes at the reserved document position with a source guard.
// RU: Отправить проверенные байты в зарезервированной позиции с проверкой исходника.
commitDesktopClipSource = function(draft, source, test, revision) {
    var editor = draft.editor;
    var entry = draft.entry;
    draft.entry = false;
    draft.committing = true;
    entry[0] = ["clipProperty", draft.slot, draft.sourceField, source, [draft.number, draft.original]];
    entry[1] = function(reply) {
        if (!draft.closed * !editor.closed) {
            var applied = _root.applyDesktopSVG(editor, reply);
            if (!draft.closed) {
                var message = reply[9][5];
                if (!message) {
                    draft.original = source;
                    draft.synced = revision;
                    message = "Code applied";
                }
                var close = draft.applyingClose * !reply[9][5];
                var completed = _root.finishDesktopClipApply(draft, message);
                draft.applyingClose = false;
                if (close) {
                    var retired = _root.completeDesktopClipClose(draft);
                }
                if (!reply[9][5] && test && draft.profile != 3) {
                    var stopped = _root.stopDesktopSVGTest(editor);
                    var preview = _root.testDesktopSVGMovie(editor, draft.slot);
                }
            }
        }
    };
    entry.fitting = false;
    var next = _root.sendDesktopEditorJob(editor);
};


// EN: Compile a frozen text snapshot on the selected detached compiler route.
// RU: Проверить снимок текста через отдельный поток выбранного компилятора.
checkDesktopClipSource = function(draft, text, test, revision) {
    var task = _root.checkDesktopFrameText(text, _root.desktopFrameTextBytes,
        _root.desktopCompileFrame, draft.profile);
    draft.check = task;
    var watched = task.onDone(function(result) {
        if (!draft.closed * !draft.editor.closed) {
            draft.check = false;
            var value = result.value;
            if (!result.status * !!value * !value.indexOf("k")) {
                var code = value.substr(1).split("|")[0];
                if (draft.profile == 2) {
                    code = _root.rememberDesktopFrameActions(draft.editor, value);
                }
                var committed = _root.commitDesktopClipSource(draft, code, test, revision);
            } else {
                var message = "MovieClip compiler unavailable";
                if (!result.status * !!value) {
                    message = value.substr(1);
                }
                var refused = _root.finishDesktopClipApply(draft, message);
            }
        }
    });
};


// EN: Freeze prior typing before compile. Later keystrokes can update the draft.
// RU: Зафиксировать набранное перед компиляцией. Дальнейший ввод меняет черновик.
applyDesktopClipSource = function(draft, test) {
    var editor = draft.editor;
    if (!!draft.frame * !draft.applying * !draft.detached * !editor.closed *
        (!draft.closeRequest + !!draft.applyingClose)) {
        draft.applying = true;
        draft.message = "Checking AS" + draft.profile;
        var entry = [["view"], false];
        entry.fitting = true;
        draft.entry = entry;
        var reserved = editor.queue.push(entry);
        var frozen = _root.queueDesktopEditorJob(draft, ["snapshot", 8192], function(reply) {
            if (!draft.closed * !editor.closed) {
                if (reply[3]) {
                    var checked = _root.checkDesktopClipSource(draft, reply[2], test, reply[4]);
                } else {
                    var refused = _root.finishDesktopClipApply(draft, "AS" + draft.profile + " source exceeds 8192 UTF-8 bytes");
                }
            }
        });
        var shown = _root.showDesktopClipSource(draft);
    }
};
