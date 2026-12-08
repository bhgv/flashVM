// Copyright (c) 2026 bhgv
// EN: Format copied Watch values and expose explicit per-field display commands.
// RU: Форматировать копии значений Watch с отдельным выбором представления поля.


// EN: Render copied Latin-1 bytes on a single line without evaluating the guest.
// RU: Показать скопированные байты Latin-1 в одной строке без исполнения гостя.
desktopWatchLatin = function(raw) {
    var digits = "0123456789abcdef";
    var result = [];
    var at = 0;
    while (Math.max(0, raw.length - at - 1)) {
        var byte = digits.indexOf(raw.charAt(at)) * 16 + digits.indexOf(raw.charAt(at + 1));
        var added = result.push(String.fromCharCode(Math.max(32, byte)));
        at = at + 2;
    }
    return result.join("");
};


// EN: Return a bounded representation for this copied field, including its type.
// RU: Вернуть представление скопированного поля вместе с типом.
desktopWatchValue = function(field, format) {
    if (!format) {
        format = "";
    }
    var kind = field[2];
    var value = field[4];
    var raw = field[8];
    if (!kind.indexOf("string")) {
        value = "\"" + value + "\"";
        if (!format.indexOf("Hex")) {
            value = "0x" + raw.split("-").join("");
        }
        if (!format.indexOf("Latin-1")) {
            value = "\"" + _root.desktopWatchLatin(raw) + "\"";
        }
    }
    if (!kind.indexOf("number") * !!format.length) {
        var number = field[4] * 1;
        if (!(number - Math.floor(number)) * !Math.max(0, Math.abs(number) - 2147483647)) {
            var prefix = "0x";
            var base = 16;
            if (!format.indexOf("Binary")) {
                prefix = "0b";
                base = 2;
            }
            if (!format.indexOf("Binary") + !format.indexOf("Hex")) {
                var magnitude = Math.abs(number);
                value = prefix + magnitude.toString(base);
                if (Math.max(0, 0 - number)) {
                    value = "-" + value;
                }
            }
        }
    }
    if (_root.desktopWatchIdentity(field[1])) {
        value = value + " #" + field[1].substr(1);
    }
    return kind + "  " + value;
};


// EN: Offer formats for primitive values and a link view for inspectable objects.
// RU: Предложить форматы простых значений и схему связей доступных объектов.
desktopWatchRowActions = function(watch, row) {
    var field = row[0];
    var path = row[1];
    var labels = [];
    if (path) {
        var pin = "Watch this field";
        if (_root.desktopWatchIsPinned(watch, path)) {
            pin = "Remove from Watch";
        }
        var added = labels.push(pin);
        if (!field[2].indexOf("string")) {
            var added = labels.push("UTF-8", "Latin-1", "Hex bytes");
        }
        if (!field[2].indexOf("number")) {
            var added = labels.push("Decimal", "Hex", "Binary");
        }
    }
    if (_root.desktopWatchIdentity(field[1]) * !!watch.parents[field[1]]) {
        var added = labels.push("Show links");
    }
    return labels;
};


// EN: Apply a command to the selected copied field, never to the live guest.
// RU: Применить команду к выбранной копии поля без обращения к живой VM.
applyDesktopWatchRowAction = function(watch, row, action) {
    if (!(action.indexOf("Watch this") * action.indexOf("Remove from"))) {
        var toggled = _root.toggleDesktopWatchPin(watch, row[1]);
    } else {
        if (!action.indexOf("Show links")) {
            watch.focus = row[0][1];
            watch.mode = 1;
            watch.top = 0;
        } else {
            var path = row[1];
            var scope = watch.paths[path][2];
            watch.formats[scope + "/" + path] = action;
        }
    }
};
