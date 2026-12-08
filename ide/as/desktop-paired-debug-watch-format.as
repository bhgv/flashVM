// Copyright (c) 2026 bhgv
// EN: Format copied Watch values and expose explicit per-field display commands.
// RU: Форматировать копии значений Watch с отдельным выбором представления поля.


// EN: Render copied Latin-1 bytes on a single line without evaluating the guest.
// RU: Показать скопированные байты Latin-1 в одной строке без исполнения гостя.
desktopWatchLatin = function(raw) {
    var digits = "0123456789abcdef";
    var result = [];
    var at = 0;
    while (at + 1 < raw.length) {
        var byte = (digits.indexOf(raw.charAt(at)) << 4) | digits.indexOf(raw.charAt(at + 1));
        var added = result.push(String.fromCharCode(Math.max(32, byte)));
        at = at + 2;
    }
    return result.join("");
};


// EN: Return a bounded representation for this copied field, including its type.
// RU: Вернуть представление скопированного поля вместе с типом.
desktopWatchValueText = function(field, format) {
    if (!format) {
        format = "";
    }
    var kind = field[2];
    var value = field[4];
    var raw = field[8];
    if (kind.indexOf("string") == 0) {
        value = "\"" + value + "\"";
        if (format == "Hex bytes") {
            value = "0x" + raw.split("-").join("");
        }
        if (format == "Latin-1") {
            value = "\"" + _root.desktopWatchLatin(raw) + "\"";
        }
    }
    if (kind.indexOf("number") == 0 && format.length) {
        var number = field[4] * 1;
        if (number == Math.floor(number) && Math.abs(number) <= 2147483647) {
            var prefix = "0x";
            var base = 16;
            if (format == "Binary") {
                prefix = "0b";
                base = 2;
            }
            if (format == "Binary" || format == "Hex") {
                var magnitude = Math.abs(number);
                value = prefix + magnitude.toString(base);
                if (number < 0) {
                    value = "-" + value;
                }
            }
        }
    }
    if (_root.desktopWatchIdentity(field[1])) {
        value = value + " #" + field[1].substr(1);
    }
    return value;
};


// EN: Include the copied type on screen while allowing the clipboard to use the value alone.
// RU: Указать тип на экране и позволить буферу получить только значение.
desktopWatchValue = function(field, format) {
    var value = _root.desktopWatchValueText(field, format);
    var text = field[2];
    if (value) {
        text = text + "  " + value;
    }
    return text;
};


// EN: Offer formats for primitive values and a link view for inspectable objects.
// RU: Предложить форматы простых значений и схему связей доступных объектов.
desktopWatchRowActions = function(watch, row) {
    var field = row[0];
    var path = row[1];
    var labels = [];
    if (path && ((!row.removed && watch.paths[path]) || row[9])) {
        var pin = "Watch this field";
        if (row[9] || _root.desktopWatchIsPinned(watch, path)) {
            pin = "Remove from Watch";
        }
        var added = labels.push(pin);
        if (field[2].indexOf("string") == 0) {
            var added = labels.push("UTF-8", "Latin-1", "Hex bytes");
        }
        if (field[2].indexOf("number") == 0) {
            var added = labels.push("Decimal", "Hex", "Binary");
        }
    }
    if (field[2] && field[2] != "Unavailable") {
        var copy = "Copy value";
        if (row.removed) {
            copy = "Copy previous value";
        }
        var added = labels.push(copy);
    }
    if (path) {
        var added = labels.push("Copy path");
    }
    if (watch.mode == 2 && _root.desktopWatchReferenceDisplay(watch, row)) {
        var added = labels.push("Follow reference");
    }
    if (_root.desktopWatchIdentity(field[1]) && watch.parents[field[1]]) {
        var added = labels.push("Show links");
    }
    return labels;
};


// EN: Apply a command to the selected copied field, never to the live guest.
// RU: Применить команду к выбранной копии поля без обращения к живой VM.
applyDesktopWatchRowAction = function(watch, row, action, canvas) {
    if (action == "Copy value" || action == "Copy previous value" || action == "Copy path") {
        var copied = _root.copyDesktopWatchRow(watch, row, action == "Copy path");
    } else {
        if (action == "Watch this field" || action == "Remove from Watch") {
            if (row[9]) {
                var at = 0;
                while (at < watch.pinned.length && watch.pinned[at] != row[9]) {
                    at = at + 1;
                }
                var removed = _root.removeDesktopWatchPin(watch, at);
            } else {
                var toggled = _root.toggleDesktopWatchPin(watch, row[1]);
            }
        } else {
            if (action == "Follow reference") {
                var target = _root.desktopWatchReferenceDisplay(watch, row);
                if (target) {
                    var followed = _root.followDesktopWatchDisplay(watch, canvas.displayViewport, target);
                }
            } else {
                if (action == "Show links") {
                    watch.focus = row[0][1];
                    watch.mode = 1;
                    watch.top = 0;
                } else {
                    var path = row[1];
                    var scope = watch.paths[path][2];
                    if (row[9]) {
                        scope = row[9][2];
                    }
                    watch.formats[scope + "/" + path] = action;
                }
            }
        }
    }
};
