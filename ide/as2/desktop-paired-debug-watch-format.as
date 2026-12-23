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
    if (kind.indexOf("number") == 0 && (format == "Hex" || format == "Binary")) {
        var number = value * 1;
        if (isFinite(number)) {
            var base = 16;
            if (format == "Binary") {
                base = 2;
            }
            value = _root.desktopWatchRadix(number, base);
        }
    }
    if ((kind == "word" || kind == "byte") && (format == "Decimal" || format == "Binary")) {
        value = _root.desktopWatchWordRadix(value, format);
    }
    if (kind == "big" && format != "Hex") {
        var sign = "";
        if (value.charAt(0) == "-") {
            sign = "-";
            value = value.substr(1);
        }
        var radix = "Decimal";
        if (format == "Binary") {
            radix = format;
        }
        value = sign + _root.desktopWatchWordRadix(value, radix);
    }
    if (_root.desktopWatchIdentity(field[1])) {
        if (value.charAt(0) == "@" && (kind == "object" || kind == "dictionary" || kind == "entry")) {
            value = "";
        }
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
        if (field[2].indexOf("number") == 0 || field[2] == "word" || field[2] == "byte" || field[2] == "big") {
            var added = labels.push("Decimal", "Hex", "Binary");
        }
    }
    if (field[2] && field[2] != "Unavailable" && field[2] != "Not captured") {
        var copy = "Copy value";
        if (row.removed) {
            copy = "Copy previous value";
        }
        var added = labels.push(copy);
    }
    var movieValue = watch.localEditor && watch.localEditor.sceneMovie.setWatchValue &&
        watch.taskId * 1 == 0 && field[3] && (field[2] == "number" || field[2] == "boolean" || field[2] == "string");
    if (watch.ready && !row.removed && (movieValue || _root.desktopDisWatchEditable(watch, row))) {
        var added = labels.push("Edit value…");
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
    if (_root.canReadDesktopWatchPage(watch, field[1], path)) {
        var added = labels.push("Read more fields");
    }
    return labels;
};


// EN: Dispatch a stop-scoped edit or apply a display command to the selected copy.
// RU: Передать правку для конкретной остановки либо изменить представление копии.
applyDesktopWatchRowAction = function(watch, row, action, canvas) {
    if (action == "Read more fields") {
        var requested = _root.readDesktopWatchPage(watch, row);
    } else {
        if (action == "Edit value…") {
            var opened = _root.openDesktopWatchValue(watch, row, canvas._parent);
        } else {
            var applied = _root.applyDesktopCopiedWatchAction(watch, row, action, canvas);
        }
    }
};


// EN: Apply a display-only command to the copied field or its pin.
// RU: Применить команду отображения к скопированному полю или его карточке.
applyDesktopCopiedWatchAction = function(watch, row, action, canvas) {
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
