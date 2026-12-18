// Copyright (c) 2026 bhgv
// EN: Share copied row captions and values across the Watch tree, cards and clipboard.
// RU: Использовать общие подписи и значения в дереве, карточках и буфере Watch.


// EN: Resolve a rendered row's label, format and raw field in its own scope.
// RU: Найти подпись, формат и исходное поле строки в её области видимости.
desktopWatchRowData = function(watch, row) {
    var path = row[1];
    var field = row[0];
    var entry = watch.paths[path];
    if (row.removed) {
        entry = watch.removed[path];
    }
    var name = entry[1] || field[3];
    var scope = entry[2];
    var pin = row[9];
    if (pin) {
        name = pin[1];
        scope = pin[2];
    }
    return [name, watch.formats[scope + "/" + path], field];
};


// EN: Render the last value of a removed field without presenting it as live data.
// RU: Показать последнее значение удалённого поля отдельно от текущих данных.
desktopWatchRowValue = function(watch, row) {
    var data = _root.desktopWatchRowData(watch, row);
    var value = "";
    if (row.removed) {
        var previous = _root.desktopWatchValueText(data[2], data[1]) || data[2][2];
        value = "Removed · " + previous;
    } else {
        value = _root.desktopWatchValue(data[2], data[1]);
    }
    return value;
};


// EN: Copy the shown path or formatted value to the same clipboard used by source editors.
// RU: Копировать путь или значение в буфер, которым пользуются редакторы исходников.
copyDesktopWatchRow = function(watch, row, copyPath) {
    var data = _root.desktopWatchRowData(watch, row);
    var message = "Value copied to IDE clipboard";
    if (copyPath) {
        var copied = _root.copyDesktopClipboard(data[0]);
        message = "Path copied to IDE clipboard";
    } else {
        var copied = _root.copyDesktopClipboard(_root.desktopWatchValueText(data[2], data[1]) || data[2][2]);
        if (row.removed) {
            message = "Previous value copied to IDE clipboard";
        }
    }
    if (copied) {
        message = "Copied to system clipboard";
    }
    watch.sourceNote = message;
};


// EN: Spell identifier, indexed and quoted field names without losing literal dots or spaces.
// RU: Записать имена, индексы и строковые ключи, сохранив буквальные точки и пробелы.
desktopWatchMemberLabel = function(name) {
    var label = "";
    if (_root.desktopCodeName(name.charCodeAt(0), true)) {
        var at = 1;
        while (at < name.length && _root.desktopCodeName(name.charCodeAt(at), false)) {
            at = at + 1;
        }
        if (at == name.length) {
            label = "." + name;
        }
    }
    if (!label && name.charAt(0) == "[" && name.charAt(name.length - 1) == "]") {
        var number = _root.desktopDebugLiteralIndex([name.substring(1, name.length - 1), 3]);
        if (number) {
            label = name;
        }
    }
    if (!label) {
        label = "[\"" + name.split("\\").join("\\\\").split("\"").join("\\\"") + "\"]";
    }
    return label;
};
