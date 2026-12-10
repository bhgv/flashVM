// Copyright (c) 2026 bhgv
// EN: Own one source buffer and a sleeping OS thread per live editor pane.
// RU: Владеть одним исходником и ожидающим системным потоком на каждое окно редактора.


// EN: Start the worker for editor with source, selection anchor and caret.
// Command and reply channels carry payloads; the captures wake the two owners.
// RU: Запустить поток редактора с исходником, началом выделения и кареткой.
// Каналы несут данные, захваты будят получателей команд и ответов.
startDesktopEditorWorker = function(editor, source, anchor, caret) {
    var commands = new Channel(1);
    var replies = new Channel(1);
    var editorCommand = 0;
    var editorResponse = 0;
    var work = asinc function(initial, builders, behavior, project) {
        var requests = new Channel(initial[3]);
        var responses = new Channel(initial[4]);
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
            if (editorCommand > handled) {
                var next = requests.recv();
                handled = next[0];
                var response = false;
                if (next[1].indexOf("breakPoint") == 0) {
                    response = [handled, "breakPoint", caretLine(model)];
                } else {
                    if (next[1] == "centerLine" || next[1] == "syncDebugSource" || next[1] == "compilerDiagnostic") {
                        response = sourceNavigation(model, next, project);
                    } else {
                        if (next[1].indexOf("AttachedEdit") > 0) {
                            response = attachedEdit(model, next, project, sourceNavigation);
                        } else {
                            response = operate(model, next, edit, navigation, project, search);
                        }
                    }
                }
                var queued = responses.send(response);
                editorResponse = handled;
            } else {
                var wake = Async.wait();
            }
        }
    };
    editor.sequence = 0;
    editor.send = function(message) {
        var queued = commands.send(message);
        editorCommand = message[0];
    };
    var subscribed = editorResponse.onChangeVarAsinc(function(previous, sequence) {
        if (!editor.closed && editor.pending && editor.sequence == sequence) {
            // EN: The worker sends the reply before publishing its sequence.
            // RU: Поток редактора отправляет ответ перед публикацией номера.
            var current = replies.recv();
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
    editor.task = work([source, anchor, caret, commands.token, replies.token],
        [_root.makeDesktopEditorModel, _root.setDesktopEditorScalars, _root.setDesktopEditorCoordinates,
            _root.setDesktopEditorHistory],
        [_root.makeDesktopEditorKeys, _root.makeDesktopEditorNavigation, _root.runDesktopEditorCommand,
            _root.searchDesktopEditor, _root.desktopEditorCaretLine, _root.navigateDesktopDebugEditor, _root.editDesktopAttachedSource],
        _root.projectDesktopEditor);
    var watched = editor.task.onDone(function(result) {
        var removed = editorResponse.onChangeVarAsinc(null);
        var commandsClosed = commands.close();
        var repliesClosed = replies.close();
        var finished = _root.finishDesktopEditorWorker(editor);
        if (!editor.closed) {
            var analysis = _root.stopDesktopEditorAnalysis(editor);
            var symbols = _root.stopDesktopCodeIndex(editor);
            var completion = _root.closeDesktopCodeCompletion(editor, false);
            var failed = _root.desktopEditorError(editor, "Editor task stopped (status " + result.status + ")");
        }
    });
};
