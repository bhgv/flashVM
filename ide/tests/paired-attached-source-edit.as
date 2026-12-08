// Copyright (c) 2026 bhgv
// EN: Verify ordinary editor Apply, Cancel and persisted source through the attached view.
// RU: Проверить Apply, Cancel и запись исходника из подключённого просмотра.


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


// EN: Edit, save, then reject an external conflict and discard the later local edit.
// RU: Изменить и сохранить текст, затем отменить следующую правку без закрытия редактора.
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
            trace("PASS attached Apply saved the accepted text and Cancel kept the ordinary editor open");
            var closed = _root.hideDesktopDebugTabs(group, false);
            movieDebugTestPhase = 11;
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
};
