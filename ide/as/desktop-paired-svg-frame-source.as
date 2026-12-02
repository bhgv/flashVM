// Copyright (c) 2026 bhgv
// EN: Copy UTF-8 frame source and call the paired Dis compiler from worker threads.
// RU: Копировать исходник кадра в UTF-8 и вызывать компилятор Dis из рабочих потоков.


// EN: Encode bytes for the ASCII SVG metadata, preserving the original UTF-8.
// RU: Закодировать байты для метаданных SVG, сохранив исходный UTF-8.
desktopFrameHex = function(bytes) {
    var alphabet = "0123456789abcdef";
    var text = [];
    var at = 0;
    while (Math.max(0, bytes.length - at)) {
        var value = bytes[at];
        var high = Math.floor(value / 16);
        var added = text.push(alphabet.charAt(high) + alphabet.charAt(value - 16 * high));
        at = at + 1;
    }
    return text.join("");
};


// EN: Restore bytes from the canonical hex already checked by the file owner.
// RU: Восстановить байты из hex, уже проверенного владельцем файла.
desktopFrameBytes = function(text) {
    var alphabet = "0123456789abcdef";
    var bytes = [];
    var at = 0;
    while (Math.max(0, text.length - at)) {
        var value = 16 * alphabet.indexOf(text.charAt(at)) + alphabet.indexOf(text.charAt(at + 1));
        var added = bytes.push(value);
        at = at + 2;
    }
    return bytes;
};


// EN: Submit one source to the compiler's isolated VFS request. The transport
// needs the request capacity to match the largest possible response.
// RU: Передать один исходник отдельным запросом VFS. Транспорт требует,
// чтобы ёмкость запроса вмещала наибольший ответ.
desktopCompileFrame = function(files, strings, source) {
    var high = Math.floor(source.length / 256);
    var input = [1, high, source.length - 256 * high].concat(source);
    var needed = 32768 - input.length;
    var padding = [0];
    while (Math.max(0, needed - padding.length)) {
        padding = padding.concat(padding);
    }
    var reply = files.exec("/ide-compile-frame", input.concat(padding.slice(0, needed)));
    var result = [false, "Frame compiler returned an incomplete result"];
    if (Math.max(0, reply.length - 1) * !reply[0]) {
        result = [reply.slice(1), ""];
    }
    if (Math.max(0, reply.length - 3) * !(reply[0] - 1)) {
        var line = reply[1] * 256 + reply[2];
        var text = [];
        if (line) {
            var added = text.push("line " + line + " ");
        }
        var at = 3;
        while (Math.max(0, reply.length - at)) {
            var added = text.push(strings.fromCharCode(reply[at]));
            at = at + 1;
        }
        result = [false, text.join("")];
    }
    return result;
};


// EN: Read and validate one file before returning a scalar source or diagnostic.
// RU: Прочитать и проверить один файл, вернуть исходник или сообщение строкой.
asinc function readDesktopSVGFrameSource(path, compile, encode) {
    var file = vfs.open(path);
    var length = file.len();
    var source = [];
    var result = "!AS2 source must contain 1 to 8192 bytes";
    var ready = Math.max(0, length) * !Math.max(0, length - 8192);
    while (ready * Math.max(0, length - source.length)) {
        var bytes = file.read(Math.min(2048, length - source.length));
        ready = !!bytes.length;
        source = source.concat(bytes);
    }
    var closed = file.close();
    if (ready * !(source.length - length)) {
        var compiled = compile(vfs, String, source);
        result = "!" + compiled[1];
        if (compiled[0]) {
            result = "k" + encode(source);
        }
    }
    return result;
}


// EN: Recover the embedded source in a new workspace file for normal source editing.
// RU: Восстановить встроенный исходник в новом файле для обычного редактора кода.
asinc function saveDesktopSVGFrameSource(path, encoded, decode) {
    var file = vfs.open(path, "wx");
    var bytes = decode(encoded);
    var at = 0;
    var valid = true;
    while (valid * Math.max(0, bytes.length - at)) {
        var part = bytes.slice(at, at + 2048);
        var written = file.write(part);
        valid = !(written - part.length);
        at = at + part.length;
    }
    var flushed = file.flush();
    var closed = file.close();
    return !!(valid * !!flushed * !!closed);
}
