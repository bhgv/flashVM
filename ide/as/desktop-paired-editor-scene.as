// Copyright (c) 2026 bhgv
// EN: Attach local editor buffers to the pane clips in each committed scene.
// RU: Подключать локальные буферы редакторов к клипам опубликованной сцены.


// EN: Stage identity, revision and language for the exact pending view.
// RU: Подготовить идентичность, ревизию и язык для текущего снимка.
stageDesktopEditor = function(wire) {
    var slot = ("0x" + wire.substr(37, 8)) * 1;
    if (!!desktopOpen * !wire.substr(29, 8).indexOf(desktopTicket) * slot * !Math.max(0, slot - 8)) {
        var metadata = wire.substr(93);
        var split = metadata.indexOf("\n");
        var language = metadata;
        var path = "";
        if (split + 1) {
            language = metadata.substr(0, split);
            path = metadata.substr(split + 1);
        }
        desktopStagedEditors[slot] = [("0x" + wire.substr(53, 8)) * 1,
            ("0x" + wire.substr(45, 8)) * 1, ("0x" + wire.substr(61, 8)) * 1,
            ("0x" + wire.substr(69, 8)) * 1, language,
            ("0x" + wire.substr(77, 8)) * 1, ("0x" + wire.substr(85, 8)) * 1, path];
    }
};


// EN: Start a fresh worker after receiving the complete source off-owner.
// RU: Запустить новый поток после получения полного исходника вне владельца.
loadDesktopEditor = function(editor) {
    var queued = _root.queueDesktopEditorExchange(editor, "r", [], 0, 0, function(result) {
        if (!editor.closed) {
            var reply = result.value;
            if (!result.status * !(!reply) * !reply.indexOf("k")) {
                editor.base = ("0x" + reply.substr(1, 8)) * 1;
                editor.saved = ("0x" + reply.substr(9, 8)) * 1;
                var anchor = ("0x" + reply.substr(17, 8)) * 1;
                var caret = ("0x" + reply.substr(25, 8)) * 1;
                var started = _root.startDesktopEditorWorker(editor, reply.substr(41), anchor, caret);
                var rows = _root.resizeDesktopEditor(editor);
            } else {
                var failed = _root.desktopEditorError(editor, "Cannot read source snapshot");
            }
        }
    });
};


// EN: Stop the exact old worker. Its stale callbacks cannot repaint a new pane.
// RU: Остановить прежний поток. Его колбэки не смогут рисовать в новой панели.
retireDesktopEditor = function(editor) {
    if (editor) {
        editor.closed = true;
        var key = editor.pane._dragRasterKey;
        if (!!key * !!desktopDebugTip * !(desktopDebugTip.pane._dragRasterKey - key)) {
            var tip = _root.clearDesktopDebugTip();
        }
        if (!!key * !!desktopDebugSourceMenu * !(desktopDebugSourceMenu.editor.pane._dragRasterKey - key)) {
            var menu = _root.clearDesktopDebugSourceMenu();
        }
        var analysis = _root.stopDesktopEditorAnalysis(editor);
        var symbols = _root.stopDesktopCodeIndex(editor);
        var completion = _root.closeDesktopCodeCompletion(editor, false);
        if (editor.isVector) {
            var onion = _root.resetDesktopSVGOnion(editor);
            var removedPalette = _root.removeDesktopScenePalette(editor);
            var closedDraft = _root.closeDesktopSVGFrameEditor(editor);
            var closedClips = _root.retireDesktopClipWindows(editor);
            var closedEdits = _root.retireDesktopDebugEdits(editor);
            var stoppedPreview = _root.stopDesktopSVGPlayback(editor);
            var stoppedTest = _root.stopDesktopSVGTest(editor);
            if (editor.sceneImport) {
                var canceledImage = editor.sceneImport.cancel();
            }
            if (!!editor.sceneScriptTask * !!editor.sceneScriptTask.cancel) {
                var canceledSource = editor.sceneScriptTask.cancel();
            }
        }
        if (editor.task) {
            var stopped = editor.task.cancel();
        }
        if (editor.fitTask) {
            var fit = editor.fitTask.cancel();
        }
    }
};


// EN: Rebind actors to the new clips or replace an externally changed clean buffer.
// RU: Перепривязать потоки к новым клипам или заменить чистый внешний буфер.
commitDesktopEditors = function() {
    desktopEditorActive = 0;
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var info = desktopStagedEditors[slot];
        var editor = desktopEditors[slot];
        var pane = desktopStagedEditorClips[slot];
        if (info) {
            var other = true;
            var revision = 0;
            var dirty = 0;
            if (editor) {
                other = !!(editor.instance - info[0]);
                revision = editor.base - info[1];
                if (editor.frame) {
                    dirty = editor.frame[6] - editor.synced;
                }
            }
            if (other + revision * !dirty) {
                var stopped = _root.retireDesktopEditor(editor);
                editor = [];
                editor.slot = slot;
                editor.instance = info[0];
                editor.base = info[1];
                editor.synced = 0;
                editor.rows = 0;
                editor.queue = [];
                editor.language = info[4];
                editor.path = info[7];
                editor.pane = pane;
                desktopEditors[slot] = editor;
                var loading = _root.loadDesktopEditor(editor);
            } else {
                editor.pane = pane;
                if (editor.language.indexOf(info[4]) + info[4].indexOf(editor.language) +
                    editor.path.indexOf(info[7]) + info[7].indexOf(editor.path)) {
                    editor.language = info[4];
                    editor.path = info[7];
                    editor.codeRows = false;
                    var dismissed = _root.closeDesktopCodeCompletion(editor, false);
                    if (editor.task) {
                        var language = _root.scheduleDesktopEditorAnalysis(editor);
                    }
                }
                if (revision * dirty) {
                    var conflict = _root.desktopEditorError(editor, "Source changed while local edits were pending");
                }
            }
            editor.saved = info[2];
            editor.focused = info[3];
            if (info[3] * !!pane) {
                desktopEditorActive = slot;
            }
            if (pane) {
                pane._desktopEditor = editor;
                if (editor.frame) {
                    var jump = desktopDebugWorkspaceJump;
                    if (jump && editor.path == jump[0] && editor.focused) {
                        desktopDebugWorkspaceJump = false;
                        var moved = _root.centerDesktopSourceLine(editor, jump[1]);
                    }
                    var drawn = _root.paintDesktopEditor(editor);
                    if (editor.codePopup) {
                        var popup = _root.paintDesktopCodeCompletion(editor);
                    }
                    var resized = _root.resizeDesktopEditor(editor);
                    if (!!pane.compileError * !dirty) {
                        var selected = _root.queueDesktopEditorJob(editor, ["select", info[5], info[6]], false);
                    }
                }
            }
        } else {
            var stopped = _root.retireDesktopEditor(editor);
            desktopEditors[slot] = false;
        }
        slot = slot + 1;
    }
};
