// Copyright (c) 2026 bhgv
// EN: Validate and commit an exact debugger source draft.
// RU: Проверить и записать точный черновик исходника отладчика.


// EN: Repaint an accepted apply or an error without replacing the open text buffer.
// RU: Показать результат записи или ошибку, сохранив открытый текстовый буфер.
finishDesktopDebugEdit = function(draft, message) {
    draft.applying = false;
    draft.committing = false;
    draft.message = message;
    draft.pane.status.text = message;
    var shown = _root.presentDesktopEditor(draft.pane);
};


// EN: Validate a frozen editor revision and submit it with the original source guard.
// RU: Проверить снимок редактора и передать его с проверкой исходных байтов.
applyDesktopDebugEdit = function(draft) {
    if (draft.frame && !draft.applying && !draft.closed) {
        draft.applying = true;
        if (draft.editor.movieProject) {
            var staged = _root.stageDesktopAS3Edit(draft);
        } else {
            var checked = _root.applyDesktopSceneDebugEdit(draft);
        }
    }
};


// EN: Compile a scene frame and commit it against the original source guard.
// RU: Собрать кадр сцены и применить его после проверки исходной версии.
applyDesktopSceneDebugEdit = function(draft) {
    draft.pane.status.text = "Checking AS2";
    var frozen = _root.queueDesktopEditorJob(draft, ["snapshot", 8192], function(reply) {
        if (!draft.closed) {
            if (reply[3]) {
                var checked = _root.checkDesktopFrameText(reply[2], _root.desktopFrameTextBytes, _root.desktopCompileFrame);
                draft.check = checked;
                var watched = checked.onDone(function(result) {
                    if (!draft.closed) {
                        draft.check = false;
                        var value = result.value;
                        if (!result.status && value && value.indexOf("k") == 0) {
                            var code = _root.rememberDesktopFrameActions(draft.editor, value);
                            var committed = _root.commitDesktopDebugEdit(draft, code, reply[2]);
                        } else {
                            var message = "Could not check the source";
                            if (value) {
                                message = value.substr(1);
                            }
                            var failed = _root.finishDesktopDebugEdit(draft, message);
                        }
                    }
                });
            } else {
                var failed = _root.finishDesktopDebugEdit(draft, "AS2 source exceeds 8192 UTF-8 bytes");
            }
        }
    });
};


// EN: Write to the owning timeline and queue the accepted text for the next debug build.
// RU: Записать в нужный таймлайн и передать принятый текст следующей отладочной сборке.
commitDesktopDebugEdit = function(draft, code, text) {
    var editor = draft.editor;
    draft.committing = true;
    var queued = _root.queueDesktopEditorJob(editor, ["putDebugSource", draft.debugUnit, code, draft.original, draft.sourceIdentity], function(reply) {
        if (!editor.closed) {
            var applied = _root.applyDesktopSVG(editor, reply);
            var message = reply[9][5];
            if (!message) {
                if (draft.original != code || draft.tab.text != text) {
                    if (editor.sceneDebug && editor.sceneMovie) {
                        var accepted = _root.recordDesktopDebugEdit(editor, draft, text);
                    }
                    draft.original = code;
                }
                message = "Applied";
                if (editor.movieDebugDirty) {
                    message = "Applied. Continue or Step to rebuild.";
                }
            }
            if (!draft.closed) {
                var shown = _root.finishDesktopDebugEdit(draft, message);
            }
        }
    });
};
