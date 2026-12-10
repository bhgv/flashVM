// Copyright (c) 2026 bhgv
// EN: Own one source buffer and a sleeping OS thread per live editor pane.
// RU: Владеть одним исходником и ожидающим системным потоком на каждое окно редактора.


// EN: Attach an ordered command/response exchange. Only bounded views and one
// fragment of an explicitly frozen snapshot cross the capture boundary at a time.
// RU: Подключить упорядоченный обмен. Через захваты проходят ограниченные виды
// и единственный фрагмент явно зафиксированного снимка за один ответ.
startDesktopEditorWorker = function(editor, source, anchor, caret) {
    var editorCommand = false;
    var editorResponse = false;
    var work = asinc function(initial, builders, behavior, project) {
        var makeModel = builders[0];
        var scalars = builders[1];
        var coordinates = builders[2];
        var history = builders[3];
        var makeKeys = behavior[0];
        var makeNavigation = behavior[1];
        var operate = behavior[2];
        var search = behavior[3];
        var caretLine = behavior[4];
        var sourceNavigation = behavior[5];
        var attachedEdit = behavior[6];
        var model = makeModel(initial[0], initial[1], initial[2]);
        scalars(model);
        coordinates(model);
        history(model);
        var edit = makeKeys(model);
        var navigation = makeNavigation(model);
        var handled = 0;
        model.frozen = "";
        while (true) {
            var next = editorCommand;
            if (next && next[0] > handled) {
                handled = next[0];
                if (!next[1].indexOf("breakPoint")) {
                    editorResponse = [handled, "breakPoint", caretLine(model)];
                } else {
                    if (next[1] == "centerLine" || next[1] == "syncDebugSource" || next[1] == "compilerDiagnostic") {
                        editorResponse = sourceNavigation(model, next, project);
                    } else {
                        if (next[1].indexOf("AttachedEdit") > 0) {
                            editorResponse = attachedEdit(model, next, project, sourceNavigation);
                        } else {
                            editorResponse = operate(model, next, edit, navigation, project, search);
                        }
                    }
                }
            } else {
                var wake = Async.wait();
            }
        }
    };
    editor.sequence = 0;
    editor.send = function(message) {
        editorCommand = message;
    };
    var subscribed = editorResponse.onChangeVarAsinc(function(previous, current) {
        if (!editor.closed && current && editor.pending && editor.sequence == current[0]) {
            // EN: Keep a single writer for each capture. Sequence numbers retire old messages.
            // RU: У каждого захвата один писатель. Номера команд отсеивают старые сообщения.
            var job = editor.pending;
            editor.pending = false;
            if (job[1]) {
                var callback = job[1];
                var received = callback(current);
            } else {
                var applied = _root.applyDesktopEditorReply(editor, current);
            }
            var next = _root.sendDesktopEditorJob(editor);
        }
    });
    editor.task = work([source, anchor, caret],
        [_root.makeDesktopEditorModel, _root.setDesktopEditorScalars, _root.setDesktopEditorCoordinates,
            _root.setDesktopEditorHistory],
        [_root.makeDesktopEditorKeys, _root.makeDesktopEditorNavigation, _root.runDesktopEditorCommand,
            _root.searchDesktopEditor, _root.desktopEditorCaretLine, _root.navigateDesktopDebugEditor, _root.editDesktopAttachedSource],
        _root.projectDesktopEditor);
    var watched = editor.task.onDone(function(result) {
        var removed = editorResponse.onChangeVarAsinc(null);
        var finished = _root.finishDesktopEditorWorker(editor);
        if (!editor.closed) {
            var analysis = _root.stopDesktopEditorAnalysis(editor);
            var symbols = _root.stopDesktopCodeIndex(editor);
            var completion = _root.closeDesktopCodeCompletion(editor, false);
            var failed = _root.desktopEditorError(editor, "Editor task stopped (status " + result.status + ")");
        }
    });
};
