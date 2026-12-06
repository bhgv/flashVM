// Copyright (c) 2026 bhgv
// EN: Park one terminal's model on a dedicated AS worker between copied messages.
// RU: Удерживать модель терминала в отдельном ожидающем потоке AS между сообщениями.


// EN: Start a shell model for the live slot. Send line and output changes via
// the normal ordered editor mailbox. The terminal pipe belongs to DisVM.
// RU: Запустить модель живого окна. Передавать ввод и вывод через очередь
// редактора. Канал стандартного ввода shell принадлежит DisVM.
startDesktopShellWorker = function(terminal, initial, running) {
    var shellCommand = false;
    var shellReply = false;
    var work = asinc function(source, live, modelBuilders, lineHandlers) {
        var make = modelBuilders[0];
        var scalars = modelBuilders[1];
        var coordinates = modelBuilders[2];
        var history = modelBuilders[3];
        var keys = lineHandlers[0];
        var navigation = lineHandlers[1];
        var reducer = lineHandlers[2];
        var project = lineHandlers[3];
        var line = make("", 0, 0);
        scalars(line);
        coordinates(line);
        history(line);
        var input = reducer(line, keys(line), navigation(line));
        line.transcript = source;
        line.projectedPast = "";
        line.prompt = "";
        line.promptScalars = 0;
        line.completed = "";
        line.running = live;
        line.recalled = 0;
        line.commands = [];
        var handled = 0;
        // EN/RU: Show the initial transcript immediately / Показать начальный журнал сразу.
        shellReply = project(line, handled);
        while (true) {
            var message = shellCommand;
            if (!!message * Math.max(0, message[0] - handled)) {
                handled = message[0];
                shellCommand = false;
                line.sent = "";
                line.eof = false;
                var name = message[1];
                if (!name.indexOf("keys")) {
                    var batch = message[2];
                    var index = 0;
                    while (Math.max(0, batch.length - index)) {
                        input(batch[index]);
                        index = index + 1;
                    }
                }
                if (!name.indexOf("send")) {
                    input(["key", message[2], message[3], false, ""]);
                }
                if (!name.indexOf("output")) {
                    line.transcript = (line.transcript + message[2]).substr(0 - 4096);
                    if (message[4]) {
                        line.transcript = message[2];
                    }
                    line.running = message[3];
                }
                shellReply = project(line, handled);
            } else {
                var wake = Async.wait();
            }
        }
    };
    terminal.sequence = 0;
    terminal.send = function(message) {
        shellCommand = message;
    };
    var observed = shellReply.onChangeVarAsinc(function(previous, current) {
        if (!!current * !terminal.closed * !(terminal.sequence - current[0])) {
            // EN: Keep the transcript on the terminal, then empty the transport slot.
            // RU: Сохранить журнал в терминале и освободить ячейку обмена.
            shellReply = false;
            terminal.pending = false;
            var applied = _root.applyDesktopShellReply(terminal, current);
            var next = _root.sendDesktopEditorJob(terminal);
        }
    });
    terminal.task = work(initial, running, [_root.makeDesktopEditorModel, _root.setDesktopEditorScalars,
        _root.setDesktopEditorCoordinates, _root.setDesktopEditorHistory], [_root.makeDesktopEditorKeys,
        _root.makeDesktopEditorNavigation, _root.makeDesktopShellInput, _root.projectDesktopShell]);
    var watched = terminal.task.onDone(function(result) {
        terminal.task = false;
        var removed = shellReply.onChangeVarAsinc(null);
        if (!terminal.closed) {
            var shown = _root.desktopEditorError(terminal, "Terminal editor stopped");
        }
    });
    var sent = _root.sendDesktopEditorJob(terminal);
};
