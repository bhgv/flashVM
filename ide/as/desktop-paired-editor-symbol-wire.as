// Copyright (c) 2026 bhgv
// EN: Copy declaration values between a detached AS task and its display owner.
// RU: Копировать объявления между отделённой задачей AS и владельцем изображения.


// EN: Encode rows using UTF-16 lengths so include names and paths retain all characters.
// RU: Закодировать записи по длинам UTF-16, сохраняя все символы имён и путей.
desktopCodeEncodeRows = function(rows) {
    var parts = [];
    var i = 0;
    while (Math.max(0, rows.length - i)) {
        var row = rows[i];
        var j = 0;
        while (Math.max(0, row.length - j)) {
            var value = "" + row[j];
            var stored = parts.push(value.length + ":" + value);
            j = j + 1;
        }
        i = i + 1;
    }
    return parts.join("");
};


// EN: Decode the fixed field count produced by the worker, rejecting incomplete rows.
// RU: Разобрать заданное число полей из потока, отклоняя неполные записи.
desktopCodeDecodeRows = function(text, fields, numeric) {
    var rows = [];
    var row = [];
    var at = 0;
    var valid = true;
    while (valid * Math.max(0, text.length - at)) {
        var split = text.indexOf(":", at);
        var length = text.substring(at, split) * 1;
        var end = split + 1 + length;
        valid = Math.max(0, split - at) * !Math.max(0, at - end) * !Math.max(0, end - text.length);
        if (valid) {
            var value = text.substring(split + 1, end);
            if (!(numeric.charCodeAt(row.length) - 49)) {
                value = value * 1;
            }
            var stored = row.push(value);
            if (!(row.length - fields)) {
                var record = rows.push(row);
                row = [];
            }
            at = end;
        }
    }
    return rows;
};


// EN: Copy the symbol rows and references as one primitive task result.
// RU: Скопировать записи и ссылки одним примитивным результатом задачи.
desktopCodeEncodeIndex = function(index, encode) {
    var tags = encode(index[0]);
    return tags.length + ":" + tags + encode(index[1]);
};


// EN: Restore the two detached tables, converting coordinate and flag fields.
// RU: Восстановить две таблицы с преобразованием координат и признаков.
desktopCodeDecodeIndex = function(text) {
    var split = text.indexOf(":");
    var limit = split + 1 + text.substring(0, split) * 1;
    var tags = _root.desktopCodeDecodeRows(text.substring(split + 1, limit), 8, "00011110");
    var references = _root.desktopCodeDecodeRows(text.substr(limit), 2, "01");
    return [tags, references];
};
