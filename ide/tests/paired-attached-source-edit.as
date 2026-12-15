// Copyright (c) 2026 bhgv
// EN: Verify ordinary editor Apply, Cancel and an unchanged workspace file.
// RU: Проверить Apply, Cancel и неизменность файла рабочей области.


// EN: Click a real footer button using the ordinary pane's stage coordinates.
// RU: Нажать нарисованную кнопку в координатах обычного окна.
pairedAttachedEditButton = function(editor, id) {
    var footer = editor.pane.attachedActions;
    var button = footer.getInstanceAtDepth(id);
    var point = [];
    point.x = button._x + 8;
    point.y = button._y + 6;
    var mapped = footer.localToGlobal(point);
    return _root.pressDesktopAttachedEdit(editor, 2, 1, 2, point.x, point.y);
};


// EN: Simulate an external write to the test's own workspace file.
// RU: Изменить файл тестового проекта со стороны внешнего редактора.
asinc function changePairedAttachedFile(path) {
    var file = vfs.open(path, "rw");
    var count = file.len();
    var changed = false;
    if (count > 0 && count <= 4096) {
        var bytes = file.read(count);
        if (bytes.length == count) {
            bytes[0] = 73;
            var rewound = file.seek(0);
            changed = file.write(bytes) == count && file.flush();
        }
    }
    var closed = file.close();
    return !!changed && !!closed;
}


// EN: Apply a buffer, reject an external conflict and discard the subsequent draft.
// RU: Принять буфер, проверить внешний конфликт и отменить последующий черновик.
pairedAttachedSourceEdit = function() {
    var editor = desktopEditors[desktopEditorActive];
    var group = desktopWatch.sourceGroup;
    var header = "implement Test;\n";
    var saved = "// Applied from debugger\n";
    var draft = "// Not saved\n";
    if (editor.path == "/attached-two.b" && editor.language == "limbo" && editor.frame &&
        !editor.pending && !editor.queue.length) {
        if (movieDebugTestPhase == 40 && editor.frame[5][4] == header.length && editor.pane.attachedActions) {
            trace("PASS attached source opened in the ordinary language editor at the selected line");
            var inserted = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, saved], false);
            var applied = _root.pairedAttachedEditButton(editor, 2);
            if (applied) {
                movieDebugTestPhase = 41;
            }
        }
        if (movieDebugTestPhase == 41 && editor.attachedEdit.status == "Applied") {
            movieDebugTestPhase = 43;
            var external = _root.changePairedAttachedFile(editor.path);
            var watched = external.onDone(function(reply) {
                if (!reply.status && reply.value) {
                    var inserted = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, draft], false);
                    var retried = _root.pairedAttachedEditButton(editor, 2);
                    if (retried) {
                        movieDebugTestPhase = 44;
                    }
                }
            });
        }
        if (movieDebugTestPhase == 44 && editor.attachedEdit.status == "File changed on disk. Edits kept." &&
            editor.frame[2].indexOf(draft) >= 0) {
            trace("PASS attached Apply refused to replace a file changed on disk");
            var canceled = _root.pairedAttachedEditButton(editor, 1);
            if (canceled) {
                movieDebugTestPhase = 42;
            }
        }
        if (movieDebugTestPhase == 42 && !editor.attachedEdit && !editor.pane.attachedActions &&
            editor.frame[2].indexOf(saved) >= 0 && editor.frame[2].indexOf(draft) < 0) {
            trace("PASS attached Apply kept the accepted buffer and Cancel kept the ordinary editor open");
            var name = "2f61747461636865642d74776f2e62";
            var text = "2f2f205669727475616c207265706c6163656d656e740a";
            var accepted = _root.acceptDesktopRunAsset(5, [name, text, "", ""]);
            var refreshed = _root.refreshDesktopAttachedTabs(group);
            movieDebugTestPhase = 45;
        }
        if (movieDebugTestPhase == 45 && group.active.debugText == "// Virtual replacement\n") {
            trace("PASS attached reload refreshed the open source tab from its virtual buffer");
            var reset = _root.acceptDesktopRunAsset(5, ["", "", "", ""]);
            var closed = _root.hideDesktopDebugTabs(group, false);
            movieDebugTestPhase = 11;
            // EN: The private test buffer is still dirty. End by explicitly discarding it.
            // RU: Тестовый буфер ещё изменён. Завершить тест явным сбросом.
            desktopOutgoing = "fvd1:000000010000000100010003000000010000000000000000";
        }
    }
};
