// Copyright (c) 2026 bhgv
// EN: Resolve a selected source frame and open it in a read-only source window.
// RU: Найти исходник выбранного кадра и открыть его в окне только для чтения.

desktopCrashSource = false; // EN/RU: Reusable source peek / окно просмотра исходника.


// EN: Parse a file and an exact source line from script or native text.
// RU: Прочитать файл и точную строку из скриптового или нативного кадра.
desktopCrashSourceLocation = function(address) {
    var file = false;
    var divider = address.lastIndexOf(":");
    if (divider > 0) {
        var line = Number(address.substr(divider + 1));
        if (line > 0 && line == Math.floor(line)) {
            file = [address.substring(0, divider), line];
        }
    }
    return file;
};


// EN: Split a rendered script frame into path and one-based source line.
// RU: Извлечь путь и строку от единицы из отображаемого кадра скрипта.
desktopCrashFramePosition = function(row) {
    var position = false;
    if (row.indexOf("  at ") == 0) {
        var address = "";
        var action = row.lastIndexOf(" (AVM1 +");
        if (action > 0) {
            var from = row.indexOf(" in ", 5);
            if (from > 0) {
                address = row.substring(from + 4, action);
            }
        } else {
            var pc = row.lastIndexOf(" (pc ");
            if (pc > 0) {
                var functionName = row.lastIndexOf(" in ", pc);
                if (functionName < 5) {
                    functionName = pc;
                }
                var location = row.substring(5, functionName);
                var column = location.lastIndexOf(":");
                if (column > 0) {
                    address = location.substring(0, column);
                }
            }
        }
        position = _root.desktopCrashSourceLocation(address);
    }
    if (!position && row.indexOf("  native #") == 0) {
        var source = row.indexOf(" at ", 10);
        if (source > 0) {
            var address = row.substr(source + 4).split(" (+")[0].split(" [stack candidate]")[0];
            position = _root.desktopCrashSourceLocation(address.split(" (discriminator ")[0]);
        }
    }
    if (!position && row.indexOf("  #") == 0) {
        var stamp = row.lastIndexOf(" @");
        var offset = row.lastIndexOf("+0x", stamp);
        if (stamp > 0 && offset > 0) {
            var identity = row.substr(stamp + 2).split(" ")[0];
            position = [identity, 0, row.substring(offset + 3, stamp)];
        }
    }
    return position;
};


// EN: Find a source under the installed package or its current workspace VFS.
// RU: Найти исходник в установленном пакете либо в VFS текущей рабочей области.
readDesktopCrashSource = function(path) {
    var text = undefined;
    var actionPrefix = "ide/as2/";
    var action = path.lastIndexOf(actionPrefix);
    if (action < 0) {
        actionPrefix = "ide/as/";
        action = path.lastIndexOf(actionPrefix);
    }
    var limbo = path.lastIndexOf("ide/dis/app/");
    if (action >= 0) {
        text = hostInput.readCrashSource("as/" + path.substr(action + actionPrefix.length), true);
    } else {
        if (limbo >= 0) {
            text = hostInput.readCrashSource("app/" + path.substr(limbo + 12), true);
        }
    }
    if (text == undefined) {
        var relative = path;
        if (relative.charAt(0) == "/") {
            relative = relative.substr(1);
        }
        text = hostInput.readCrashSource(relative, false);
        if (text == undefined) {
            var flash = path.lastIndexOf("/flashVM/");
            var dis = path.lastIndexOf("/disVM/");
            var component = Math.max(flash, dis);
            if (component >= 0) {
                text = hostInput.readCrashSource(path.substr(component + 1), false);
            }
        }
        if (text == undefined && path.indexOf("/") < 0 && path.substr(path.length - 2) == ".b") {
            text = hostInput.readCrashSource("app/" + path, true);
        }
    }
    return text;
};


// EN: Use the native TextField hit to select a logical report line, even when it wraps.
// RU: Найти строку отчёта по попаданию в TextField, включая переносы.
desktopCrashFrameAt = function(note, x, y) {
    var at = note.pane.getTextScalarAtPoint(3, x, y);
    var file = false;
    if (at >= 0) {
        var text = note.pane.details.text;
        at = text.scalarOffset(at);
        var start = 0;
        if (at > 0) {
            start = text.lastIndexOf("\n", at - 1) + 1;
        }
        var end = text.indexOf("\n", at);
        if (end < 0) {
            end = text.length;
        }
        file = _root.desktopCrashFramePosition(text.substring(start, end));
    }
    return file;
};


// EN: Open the clicked source frame and reveal its marked line in the preview.
// RU: Открыть исходник выбранного кадра и показать отмеченную строку.
pressDesktopCrashFrame = function(note, x, y) {
    var file = _root.desktopCrashFrameAt(note, x, y);
    if (file && !file[1] && hostInput.resolveCrashNativeFrame) {
        var symbol = hostInput.resolveCrashNativeFrame(file[0], file[2]);
        file = false;
        if (symbol) {
            file = _root.desktopCrashSourceLocation(symbol.split(" (discriminator ")[0]);
        }
        if (!file) {
            note.pane.caption.text = "Crash Report · Native source unavailable";
        }
    }
    if (file && file[1]) {
        var source = _root.readDesktopCrashSource(file[0]);
        if (source != undefined) {
            var lines = source.split("\n");
            var first = Math.max(0, file[1] - 16);
            var end = Math.min(lines.length, first + 30);
            var fragment = [];
            var row = first;
            while (row < end) {
                var text = lines[row];
                if (text.length > 100) {
                    var limit = 96;
                    var edge = text.charCodeAt(limit - 1);
                    if (edge >= 55296 && edge <= 56319) {
                        limit = limit - 1;
                    }
                    text = text.substr(0, limit) + "…";
                }
                if (row + 1 == file[1]) {
                    text = "▶ " + text;
                }
                var added = fragment.push(text);
                row = row + 1;
            }
            var caption = file[0] + ":" + file[1];
            desktopCrashSource = _root.openDesktopFloatingNote(desktopCrashSource, caption,
                fragment.join("\n"), 138, 72, false, false, "crashSource");
            desktopCrashSource.title = caption;
            desktopCrashSource.pane.caption.text = caption;
            var details = desktopCrashSource.pane.details;
            details.scroll = Math.max(1, Math.min(details.maxscroll, file[1] - first - 8));
            var shown = _root.presentDesktopEditor(desktopCrashSource.pane);
        } else {
            note.pane.caption.text = "Crash Report · Source unavailable";
        }
    }
    return !!file;
};
