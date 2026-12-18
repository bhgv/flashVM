// Copyright (c) 2026 bhgv
// EN: Attach terminal workers to the current pane and forward output-only records.
// RU: Подключать потоки терминала к текущим панелям и направлять отдельные записи вывода.


// EN: Retain identity and focus only for the exact staged view.
// RU: Запомнить идентичность и фокус строго для подготовленного снимка.
desktopShellMetadata = function(kind, wire) {
    var slot = ("0x" + wire.substr(37, 8)) * 1;
    if (!kind.indexOf("00010033") * !wire.substr(29, 8).indexOf(desktopTicket)) {
        desktopStagedTerminals[slot] = [("0x" + wire.substr(45, 8)) * 1, ("0x" + wire.substr(53, 8)) * 1];
    }
    if (!kind.indexOf("00010034")) {
        var terminal = desktopTerminals[slot];
        if (!!terminal * !(terminal.instance - ("0x" + wire.substr(29, 8)) * 1)) {
            var flags = ("0x" + wire.substr(45, 8)) * 1;
            var reset = Math.floor(flags / 2);
            var submitted = _root.queueDesktopEditorJob(terminal, ["output", wire.substr(53), flags - 2 * reset, reset], false);
        }
    }
};


// EN: Rebind live terminal panes. Startup obtains a transcript through the
// worker transport. The FIFO also retains input received before startup.
// RU: Перепривязать живые панели. Начальный журнал приходит через поток обмена.
// Очередь также сохраняет ввод до окончания запуска.
commitDesktopShells = function() {
    desktopShellActive = 0;
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var info = desktopStagedTerminals[slot];
        var terminal = desktopTerminals[slot];
        if (info) {
            if (!terminal + !!(terminal.instance - info[0])) {
                var removed = _root.retireDesktopEditor(terminal);
                terminal = [];
                terminal.slot = slot;
                terminal.instance = info[0];
                terminal.base = 0;
                terminal.queue = [];
                terminal.top = 1;
                terminal.follow = true;
                desktopTerminals[slot] = terminal;
                var loading = _root.loadDesktopShell(terminal);
            }
            terminal.pane = desktopStagedEditorClips[slot];
            terminal.focused = info[1];
            if (terminal.focused * !!terminal.pane) {
                desktopShellActive = slot;
            }
            if (terminal.pane) {
                terminal.pane._desktopTerminal = terminal;
            }
            var painted = _root.paintDesktopShell(terminal, false);
        } else {
            var removed = _root.retireDesktopEditor(terminal);
            desktopTerminals[slot] = false;
        }
        slot = slot + 1;
    }
};


// EN: Fetch the initial transcript and start the exact current slot's worker.
// RU: Получить начальный журнал и запустить поток именно текущего окна.
loadDesktopShell = function(terminal) {
    var queued = _root.queueDesktopEditorExchange(terminal, "r", [], 0, 0, function(result) {
        if (!terminal.closed) {
            if (!result.status * !result.value.indexOf("k")) {
                var running = ("0x" + result.value.substr(1, 8)) * 1;
                var started = _root.startDesktopShellWorker(terminal, result.value.substr(41), running);
            } else {
                var shown = _root.desktopEditorError(terminal, "Cannot attach to the shell");
            }
        }
    });
};
