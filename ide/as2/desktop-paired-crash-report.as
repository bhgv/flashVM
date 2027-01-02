// Copyright (c) 2026 bhgv
// EN: Present a pending DesktopIDE backtrace in a copyable floating window.
// RU: Показывать непросмотренный бэктрейс DesktopIDE в окне с копированием.


// EN: Read once per native report publication, or on an existing owner wake
// if the platform has no directory watch. Do not start a timer.
// RU: Читать по нативной публикации отчёта или при штатном пробуждении
// владельца без наблюдателя каталога. Не запускать таймер.
pollDesktopCrashReport = function() {
    if (desktopFront.windows.floatingCode && !desktopActiveDrag) {
        var revision = 0 - 1;
        if (hostInput.crashReportRevision) {
            revision = hostInput.crashReportRevision();
        }
        if (revision < 0 || revision != desktopCrashReportRevision) {
            desktopCrashReportRevision = revision;
            var report = hostInput.readCrashReport();
            if (report && (!desktopCrashReport || desktopCrashReport.closed || desktopCrashReport.text != report)) {
                desktopCrashReport = _root.openDesktopFloatingNote(desktopCrashReport, "Crash Report · Click a source frame", report,
                    112, 50, false, false, "crashReport");
                if (desktopWelcome) {
                    var welcome = _root.paintDesktopWelcome();
                    var drawn = _root.presentDesktopEditor(false, true);
                }
            }
        }
    }
};


// EN: Copy note's entire report to the system and editor clipboards on click.
// RU: Скопировать весь отчёт note в системный буфер и буфер редактора по нажатию.
copyDesktopCrashReport = function(note) {
    var copied = _root.copyDesktopClipboard(note.text);
    if (copied) {
        note.pane.caption.text = "Crash Report · Copied";
    } else {
        note.pane.caption.text = "Crash Report · Copied to IDE clipboard";
    }
};


// EN: Page the full report at line breaks so each TextField fits its scalar limit.
// RU: Делить отчёт по строкам, чтобы каждая страница помещалась в TextField.
paintDesktopCrashReportPage = function(note) {
    if (note.text != note.reportContent) {
        note.reportContent = note.text;
        note.reportPage = 0;
        var pages = [];
        var offset = 0;
        while (offset < note.text.length) {
            var end = Math.min(note.text.length, offset + 3600);
            if (end < note.text.length) {
                var newline = note.text.lastIndexOf("\n", end - 1);
                if (newline >= offset) {
                    end = newline + 1;
                } else {
                    var code = note.text.charCodeAt(end - 1);
                    if (code >= 55296 && code <= 56319) {
                        end = end - 1;
                    }
                }
            }
            var kept = pages.push(note.text.substring(offset, end));
            offset = end;
        }
        note.reportPages = pages;
    }
    note.pane.details.text = note.reportPages[note.reportPage];
    note.pane.details.scroll = 1;
    var labels = note.reportPages.length;
    if (labels > 1) {
        note.pane.caption.text = "Crash Report · " + (note.reportPage + 1) + "/" + labels;
    }
};


// EN: Switch pages without changing the saved or copied report, then repaint.
// RU: Переключить страницу, сохраняя исходный текст для файла и буфера обмена.
moveDesktopCrashReportPage = function(note, direction) {
    var page = Math.max(0, Math.min(note.reportPages.length - 1, note.reportPage + direction));
    if (page != note.reportPage) {
        note.reportPage = page;
        var painted = _root.paintDesktopCrashReportPage(note);
    }
};
