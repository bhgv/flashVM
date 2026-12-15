// Copyright (c) 2026 bhgv
// EN: Close a dirty MovieClip source through its worker and the confirmation buttons.
// RU: Закрыть изменённый исходник MovieClip через его поток и кнопки подтверждения.

clipCloseStep = 0; // EN/RU: Last operation sent / последняя отправленная операция.
clipCloseDeadline = getTimer() + 18000; // EN/RU: Limit waiting for the worker / предел ожидания потока.
clipCloseDraft = false; // EN/RU: Retained window identity / удерживаемое окно.
clipCloseMarker = "var closeProof = 7; "; // EN/RU: Unapplied source / неприменённый исходник.


// EN: Wait for real editor replies and confirm that Keep Editing preserves the draft.
// RU: Дождаться ответов редактора и проверить сохранение черновика после продолжения ввода.
pollPairedClipClose = function() {
    var editor = desktopSVG[1];
    var draft = clipCloseDraft;
    if (clipCloseStep == 0 && desktopReady && editor && editor.frame && !editor.pending && !editor.queue.length) {
        clipCloseStep = 1;
        var opened = _root.openDesktopClipSource(editor, 1);
    }
    if (clipCloseStep == 1 && editor.clipDrafts[1].frame && !editor.clipDrafts[1].pending) {
        draft = editor.clipDrafts[1];
        clipCloseDraft = draft;
        clipCloseStep = 2;
        var typed = _root.handleDesktopClipWindowKey(draft, 4, 0, 0, clipCloseMarker, false);
    }
    if (clipCloseStep == 2 && draft.frame[6] > draft.synced && !draft.pending) {
        clipCloseStep = 3;
        var held = _root.guardDesktopClipRetirement(1, "");
        if (held) {
            trace("PASS workspace close waited for a single dirty MovieClip");
        }
    }
    if (clipCloseStep == 3 && draft.confirmClose && !draft.pending &&
        draft.frame.language == "as2" && draft.pane.body.text.indexOf(clipCloseMarker) == 0 &&
        draft.frame[2] == draft.pane.body.text && desktopClipFocus == draft) {
        trace("PASS dirty MovieClip close painted the worker viewport");
        clipCloseStep = 4;
        var kept = _root.chooseDesktopClipClose(draft, 8);
    }
    if (clipCloseStep == 4 && !draft.closeRequest && !draft.confirmClose && !draft.closed &&
        draft.pane.body.text.indexOf(clipCloseMarker) == 0) {
        trace("PASS Keep Editing preserved the MovieClip draft");
        clipCloseStep = 5;
        var requested = _root.requestDesktopClipClose(draft, false, false);
    }
    if (clipCloseStep == 5 && draft.confirmClose && !draft.pending) {
        clipCloseStep = 6;
        var discarded = _root.chooseDesktopClipClose(draft, 7);
    }
    if (clipCloseStep == 6 && draft.closed && !editor.clipDrafts[1]) {
        trace("PASS Discard retired the exact MovieClip source window");
        clipCloseStep = 7;
        var fallback = _root.readDesktopAttachedSource(["/not-present.as", "/drawing.svg"]);
        var observed = fallback.onDone(function(reply) {
            if (!reply.status && reply.value.indexOf("k<svg") == 0) {
                trace("PASS a missing attached source allowed the next VFS path");
                var absent = _root.readDesktopAttachedSource(["/not-present.as"]);
                var observed = absent.onDone(function(reply) {
                    if (!reply.status && reply.value === "") {
                        trace("PASS an unavailable attached source returned without a worker fault");
                        clipCloseStep = 8;
                        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
                    }
                });
            }
        });
    }
    if (clipCloseStep != 8) {
        if (getTimer() < clipCloseDeadline) {
            var next = setTimeout(_root.pollPairedClipClose, 30);
        } else {
            trace("FAIL MovieClip source close step " + clipCloseStep);
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
};

var clipCloseTimer = setTimeout(_root.pollPairedClipClose, 30); // EN/RU: First owner-loop check / первая проверка владельца.
