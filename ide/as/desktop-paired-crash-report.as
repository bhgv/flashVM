// Copyright (c) 2026 bhgv
// EN: Present a pending DesktopIDE backtrace in a copyable floating window.
// RU: Показывать непросмотренный бэктрейс DesktopIDE в окне с копированием.


// EN: Open the pending report when the desktop has a floating layer. Limit
// filesystem queries to one per interval even during a flood of input.
// RU: Открыть отчёт после появления слоя окон. Ограничить частоту чтения
// даже при непрерывном вводе.
pollDesktopCrashReport = function() {
    var now = getTimer();
    if (now >= desktopCrashReportDue && desktopFront.windows.floatingCode && !desktopActiveDrag) {
        desktopCrashReportDue = now + 1200;
        var report = hostInput.readCrashReport();
        if (report && (!desktopCrashReport || desktopCrashReport.closed || desktopCrashReport.text != report)) {
            desktopCrashReport = _root.openDesktopFloatingNote(desktopCrashReport, "Crash Report", report,
                112, 50, false, false, "crashReport");
            if (desktopWelcome) {
                var welcome = _root.paintDesktopWelcome();
                var drawn = _root.presentDesktopEditor(false, true);
            }
        }
    }
};


// EN: Copy note's entire report to the system and editor clipboards on click.
// RU: Скопировать весь отчёт note в системный буфер и буфер редактора по нажатию.
copyDesktopCrashReport = function(note) {
    desktopEditorClipboard = note.text;
    var copied = hostInput.copyText(note.text);
    if (copied) {
        note.pane.caption.text = "Crash Report · Copied";
    } else {
        note.pane.caption.text = "Crash Report · Copied to IDE clipboard";
    }
};
