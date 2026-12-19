// Copyright (c) 2026 bhgv
// EN: Freeze a Test or Debug request across the SVG and its MovieClip source workers.
// RU: Фиксировать запрос Test или Debug в потоках SVG и исходников MovieClip.


// EN: Deliver the gathered drafts when the document reply and all typed snapshots are ready.
// RU: Передать собранные черновики после ответа документа и всех снимков текста.
finishDesktopSVGTestSnapshot = function(batch) {
    var editor = batch.editor;
    if (!editor.closed && editor.sceneTesting && editor.movieTicket == batch.ticket &&
        !!batch.reply && !batch.pending) {
        var launched = _root.prepareDesktopSVGGuest(editor, batch.focus, batch.reply, batch.drafts);
    }
};


// EN: Accept only this draft read. A closing or failed worker ends the pending Test.
// RU: Принять только текущее чтение черновика. Закрытый или отказавший поток завершает ожидание Test.
finishDesktopMovieDraftRead = function(draft, batch, reply) {
    if (draft.movieDraftRead == batch) {
        draft.movieDraftRead = false;
        batch.pending = batch.pending - 1;
        var editor = batch.editor;
        if (!editor.closed && editor.sceneTesting && editor.movieTicket == batch.ticket) {
            if (!reply || draft.closed || draft.detached) {
                var failed = _root.failDesktopMovieBuild(editor, draft.title + ": MovieClip source closed before the build could read it");
            } else {
                if (!reply[3]) {
                    var failed = _root.failDesktopMovieBuild(editor,
                        draft.title + ": AS" + draft.profile + " source exceeds 8192 UTF-8 bytes");
                } else {
                    var saved = batch.drafts.push([draft.slot, draft.number, reply[2], draft.profile]);
                    var ready = _root.finishDesktopSVGTestSnapshot(batch);
                }
            }
        }
    }
};


// EN: Submit the exact text read after already queued typing for this MovieClip.
// RU: Запросить точный текст MovieClip после ввода, уже принятого в очередь.
captureDesktopMovieDraft = function(batch, draft) {
    batch.pending = batch.pending + 1;
    draft.movieDraftRead = batch;
    var queued = _root.queueDesktopEditorJob(draft, ["snapshot", 8192], function(reply) {
        var finished = _root.finishDesktopMovieDraftRead(draft, batch, reply);
    });
};


// EN: Freeze the scene and each dirty attached MovieClip independently at launch.
// RU: Зафиксировать сцену и каждый изменённый прикреплённый MovieClip при запуске.
captureDesktopSVGTestSnapshot = function(editor, focus, ticket) {
    var batch = [];
    batch.editor = editor;
    batch.focus = focus;
    batch.ticket = ticket;
    batch.pending = 0;
    batch.drafts = [];
    var slot = 1;
    while (slot < editor.clipDrafts.length) {
        var draft = editor.clipDrafts[slot];
        if (draft && draft.profile != 3 && draft.task && !draft.closed &&
            !draft.detached && _root.dirtyDesktopClipDraft(draft)) {
            var capture = _root.captureDesktopMovieDraft(batch, draft);
        }
        slot = slot + 1;
    }
    var queued = _root.queueDesktopEditorJob(editor, ["movieSnapshot", focus], function(reply) {
        batch.reply = reply;
        var ready = _root.finishDesktopSVGTestSnapshot(batch);
    });
};


// EN: Apply copied texts to the builder's private model, checking the stable defined symbol number.
// RU: Наложить копии текста в закрытой модели сборщика, проверяя неизменный номер символа.
overlayDesktopMovieDrafts = function(scene, drafts, encode, files) {
    var failure = "";
    var at = 0;
    while (!failure && at < drafts.length) {
        var draft = drafts[at];
        var profile = draft[3];
        var entry = scene[1][draft[0] - 1];
        if (!entry[4] || entry[4][0] != draft[1]) {
            failure = "MovieClip changed before the build. Start the movie again.";
        } else {
            var source = "";
            if (draft[2].length) {
                var bytes = encode(draft[2]);
                if (!bytes) {
                    failure = entry[0] + ": AS" + profile + " source contains an invalid Unicode character";
                } else {
                    if (bytes.length > 8192) {
                        failure = entry[0] + ": AS" + profile + " source exceeds 8192 UTF-8 bytes";
                    } else {
                        source = files.hexBytes(bytes);
                    }
                }
            }
            if (!failure) {
                if (profile == 1) {
                    entry[4][3] = source;
                } else {
                    entry[4][2] = source;
                    if (entry[5]) {
                        entry[5][1][1] = source;
                    }
                }
            }
        }
        at = at + 1;
    }
    return failure;
};
