// Copyright (c) 2026 bhgv
// EN: Attach a guarded Apply and Cancel session to the ordinary workspace editor.
// RU: Подключать защищённые Apply и Cancel к обычному редактору проекта.


// EN: Consume the exact pending debugger location once its ordinary owner is ready.
// RU: Принять ожидающую позицию отладчика после готовности штатного редактора.
beginDesktopAttachedEdit = function(editor) {
    var jump = desktopDebugWorkspaceJump;
    var match = jump && editor.path == jump[0];
    if (jump && jump[3]) {
        match = desktopDisDraft && desktopDisDraft[0] == jump[0] && desktopDisDraft[2] == editor.slot;
    }
    if (match && desktopEditors[editor.slot] == editor && editor.focused && editor.frame) {
        desktopDebugWorkspaceJump = false;
        if (editor.attachedEdit) {
            var centered = _root.centerDesktopSourceLine(editor, jump[1]);
        } else {
            var edit = [];
            edit.status = "";
            edit.local = jump[2];
            editor.attachedEdit = edit;
            var resized = _root.resizeDesktopEditor(editor);
            var baseline = _root.queueDesktopEditorJob(editor, ["openAttachedEdit", jump[1]], false);
        }
    }
};


// EN: Shrink only an opted-in pane; preserve the ordinary height for Cancel.
// RU: Уменьшить только окно правки из отладчика, сохранив штатную высоту.
layoutDesktopAttachedEdit = function(editor) {
    var pane = editor.pane;
    var body = pane.body;
    if (body && editor.attachedEdit) {
        if (!pane._attachedBodyHeight) {
            pane._attachedBodyHeight = body._height;
            body._height = Math.max(1, body._height - 24);
        }
    } else {
        if (body && pane._attachedBodyHeight) {
            body._height = pane._attachedBodyHeight;
            pane._attachedBodyHeight = 0;
        }
    }
};


// EN: Paint actions inside the reserved footer of the ordinary editor.
// RU: Нарисовать команды в отведённом нижнем ряду штатного редактора.
paintDesktopAttachedEdit = function(editor) {
    var pane = editor.pane;
    var edit = editor.attachedEdit;
    var footer = pane.attachedActions;
    if (edit) {
        if (!footer) {
            footer = pane.createEmptyMovieClip("attachedActions", 16);
            footer._x = 5;
            footer._y = pane.body._y + pane.body._height + 12;
            var width = pane._hitWidth - 10;
            var fill = _root.paintDesktopSVGRect(footer, 0, 0, width, 22, 15395566);
            var cancel = _root.paintDesktopSVGSceneButton(footer, 1, "Cancel", [0, 0, 66, 20], false);
            var apply = _root.paintDesktopSVGSceneButton(footer, 2, "Apply", [68, 0, 66, 20], false);
            var label = _root.desktopCodeText(footer, "status", 3, 140, 2, width - 146, 18, 2110501);
        }
        footer.status.text = edit.status;
    } else {
        if (footer) {
            var removed = footer.removeMovieClip();
        }
    }
};


// EN: Route only the footer buttons. Cancel releases the local draft and keeps the editor.
// RU: Обработать только кнопки нижнего ряда. Cancel завершает черновик, оставляя редактор.
pressDesktopAttachedEdit = function(editor, kind, button, phase, x, y) {
    var edit = editor.attachedEdit;
    var footer = editor.pane.attachedActions;
    var handled = false;
    if (edit && footer && kind == 2 && button == 1 && phase == 2) {
        var hit = footer.getChildDepthAtPoint(x, y);
        if (hit == 1 || hit == 2) {
            handled = true;
            if (!edit.applying) {
                if (hit == 1) {
                    var canceled = _root.cancelDesktopAttachedEdit(editor);
                } else {
                    var saved = _root.applyDesktopAttachedEdit(editor);
                }
            }
        }
    }
    return handled;
};


// EN: Restore the buffer and selection that were present when the edit session began.
// RU: Восстановить буфер и выделение, бывшие при начале правки.
cancelDesktopAttachedEdit = function(editor) {
    editor.attachedEdit = false;
    var arranged = _root.resizeDesktopEditor(editor);
    var canceled = _root.queueDesktopEditorJob(editor, ["cancelAttachedEdit"], function(reply) {
        if (!editor.closed) {
            if (reply[8] == editor.synced) {
                editor.synced = reply[6];
            }
            var restored = _root.applyDesktopEditorReply(editor, reply);
        }
    });
};


// EN: Use the normal revision-bound editor transfer before asking its owner to save.
// RU: Передать ревизию штатным способом и только затем запросить запись у владельца.
applyDesktopAttachedEdit = function(editor) {
    var edit = editor.attachedEdit;
    if (edit && !edit.applying && !desktopEditorBarrier && (editor.path || edit.local)) {
        edit.applying = true;
        edit.status = "Applying";
        var painted = _root.paintDesktopAttachedEdit(editor);
        var shown = _root.presentDesktopEditor(editor.pane);
        var batch = [];
        batch.editors = [editor];
        batch.freeze = "freezeAttachedEdit";
        batch.applyEditor = editor;
        if (edit.local) {
            batch.editors = _root.workspaceDesktopEditorOwners(editor);
        }
        batch.done = function() {
            if (editor.closed || editor.attachedEdit != edit) {
                desktopEditorBarrier = false;
            } else {
                var saved = _root.queueDesktopEditorExchange(editor, "a", [], 0, 0, function(result) {
                    desktopEditorBarrier = false;
                    if (!editor.closed && editor.attachedEdit == edit) {
                        var accepted = !result.status && result.value && result.value.indexOf("k") == 0;
                        edit.applying = false;
                        edit.status = "Apply failed. Edits kept";
                        if (result.value && result.value.indexOf("!") == 0 && result.value.length > 1) {
                            edit.status = result.value.substr(1);
                        }
                        if (accepted) {
                            editor.saved = ("0x" + result.value.substr(9, 8)) * 1;
                            var baseline = _root.queueDesktopEditorJob(editor, ["acceptAttachedEdit"], false);
                            edit.status = "Applied";
                        }
                        var drawn = _root.paintDesktopAttachedEdit(editor);
                        var shown = _root.presentDesktopEditor(editor.pane);
                    }
                });
            }
        };
        batch.failed = function() {
            edit.applying = false;
            if (!editor.closed && editor.attachedEdit == edit) {
                edit.status = "Source changed. Edits kept";
                var drawn = _root.paintDesktopAttachedEdit(editor);
                var shown = _root.presentDesktopEditor(editor.pane);
            }
        };
        desktopEditorBarrier = batch;
        var started = _root.continueDesktopEditorSync(batch);
    }
};
