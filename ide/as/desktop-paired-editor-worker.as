// Copyright (c) 2026 bhgv
// EN: Own one source buffer and a sleeping OS thread per live editor pane.
// RU: Владеть одним исходником и ожидающим системным потоком на каждое окно редактора.


// EN: Start the worker for editor with source, selection anchor and caret.
// Process-local FIFOs carry payloads; the captures wake the two owners.
// RU: Запустить поток редактора с исходником, началом выделения и кареткой.
// Очереди процесса несут данные, захваты будят получателей команд и ответов.
startDesktopEditorWorker = function(editor, source, anchor, caret) {
    var commands = new Channel("local", 1);
    var replies = new Channel("local", 1);
    var editorCommand = 0;
    var editorResponse = 0;
    var receivedView = false;
    var receivedLanguage = editor.language; // EN/RU: Language of the in-flight request / язык текущей команды.
    var work = asinc function(initial, builders, behavior, projection) {
        var requests = initial[3];
        var responses = initial[4];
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
        var insertion = behavior[7];
        var model = makeModel(initial[0], initial[1], initial[2]);
        scalars(model);
        coordinates(model);
        history(model);
        var edit = makeKeys(model);
        var navigation = makeNavigation(model);
        var draw = projection[0];
        var visibleRows = projection[1];
        var language = initial[5];
        var prefixAt = 0;
        var prefixState = 0;
        // EN: Send the incoming lexer state, never the colors of the visible source.
        // RU: Передавать начальное состояние лексера без цветов видимого текста.
        var project = function(model, sequence) {
            var view = draw(model, sequence, visibleRows);
            var first = view[5][0];
            if (first < prefixAt || model.changedAt <= prefixAt) {
                prefixAt = 0;
                prefixState = 0;
            }
            if (first > prefixAt) {
                prefixState = ProgramEditor.state(model.text.substring(prefixAt, first), language, prefixState);
                prefixAt = first;
            }
            view[4] = prefixState;
            model.changedAt = model.text.length;
            return view;
        };
        var handled = 0;
        var sentView = false;
        model.frozen = "";
        while (true) {
            if (editorCommand > handled) {
                var next = requests.recv();
                handled = next[0];
                // EN: Reply sequences are unique. Publish once, after preparing the reply.
                // RU: Номера ответов уникальны. Публиковать только готовый ответ.
                if (next[1] == "language") {
                    language = next[2];
                    prefixAt = 0;
                    prefixState = 0;
                    sentView = false;
                }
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
                var payload = response;
                var compact = false;
                if (response[1] == "view") {
                    compact = insertion(next, sentView, response);
                    // EN: Reuse the last delivered viewport when only the selection changes.
                    // RU: Использовать последний переданный фрагмент, если меняется лишь выделение.
                    if (sentView && response[6] == sentView[6] && response[7] == sentView[7] &&
                        response[5][0] == sentView[5][0] && response[5][7] == sentView[5][7] &&
                        !response[9] && !sentView[9]) {
                        payload = [handled, "selection", response[5]];
                    }
                    sentView = response;
                } else {
                    if (response[1] == "notice") {
                        sentView = response[3];
                    }
                }
                if (compact) {
                    editorResponse = compact;
                } else {
                    var queued = responses.send(payload);
                    editorResponse = handled;
                }
            } else {
                var wake = Async.wait();
            }
        }
    };
    editor.sequence = 0;
    editor.send = function(message) {
        var queued = commands.send(message);
        if (message[1] == "language") {
            receivedLanguage = message[2];
        }
        editorCommand = message[0];
    };
    var subscribed = editorResponse.onChangeVarAsinc(function(previous, notice) {
        var fields = ("" + notice).split("\n");
        var sequence = Number(fields[0]);
        if (!editor.closed && editor.pending && editor.sequence == sequence) {
            var current = false;
            if (fields.length == 7) {
                var offset = Number(fields[2]);
                var oldText = receivedView[0];
                var removed = Number(fields[3]);
                var text = oldText.substring(0, offset) + fields[5] + oldText.substr(offset + removed);
                var coordinates = fields[4].split(",");
                var at = 0;
                while (at < coordinates.length) {
                    coordinates[at] = Number(coordinates[at]);
                    at = at + 1;
                }
                current = [sequence, "view", text, receivedView[1], Number(fields[6]), coordinates, Number(fields[1]), receivedView[3]];
                current.editDelta = [offset, fields[5], removed];
            } else {
                // EN: The worker sends a full reply before publishing its sequence.
                // RU: Поток редактора отправляет полный ответ перед публикацией номера.
                current = replies.recv();
            }
            if (current[1] == "selection") {
                current = [current[0], "view", receivedView[0], receivedView[1], receivedView[4],
                    current[2], receivedView[2], receivedView[3]];
            }
            var view = current;
            if (current[1] == "notice") {
                view = current[3];
            }
            if (view[1] == "view") {
                // EN: Stamp every paintable reply before normal repaint or a command callback.
                // RU: Задать язык каждого вида до штатной перерисовки или колбэка команды.
                view.language = receivedLanguage;
                receivedView = [view[2], view[3], view[6], view[7], view[4]];
            }
            var job = editor.pending;
            editor.pending = false;
            if (job[1]) {
                var callback = job[1];
                var received = callback(current);
            } else {
                var applied = _root.applyDesktopEditorReply(editor, current, job.clipboardTicket);
            }
            var next = _root.sendDesktopEditorJob(editor);
        }
    });
    editor.task = work([source, anchor, caret, commands, replies, editor.language],
        [_root.makeDesktopEditorModel, _root.setDesktopEditorScalars, _root.setDesktopEditorCoordinates,
            _root.setDesktopEditorHistory],
        [_root.makeDesktopEditorKeys, _root.makeDesktopEditorNavigation, _root.runDesktopEditorCommand,
            _root.searchDesktopEditor, _root.desktopEditorCaretLine, _root.navigateDesktopDebugEditor, _root.editDesktopAttachedSource, _root.packDesktopEditorInsertion],
        [_root.projectDesktopEditor, _root.desktopEditorVisibleRows]);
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
