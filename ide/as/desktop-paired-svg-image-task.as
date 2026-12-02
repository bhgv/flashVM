// Copyright (c) 2026 bhgv
// EN: Read copied image bytes through the workspace VFS without blocking the owner.
// RU: Читать данные изображения через VFS рабочего каталога вне потока владельца.


// EN: Read a bounded workspace file, encode it for SVG and verify it with the
// same decoder used when reopening the saved scene. The task owns its VFS handle.
// RU: Прочитать ограниченный файл, закодировать его для SVG и проверить
// декодером, используемым при открытии сцены. Дескриптор принадлежит задаче.
asinc function readDesktopSVGImage(path) {
    var file = vfs.open(path);
    var size = file.len();
    var alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    var full = Math.max(0, size) * !Math.max(0, size - 196608);
    var parts = [];
    var tail = [];
    var format = "";
    var offset = 0;
    while (full * Math.max(0, size - offset)) {
        var bytes = file.read(Math.min(1536, size - offset));
        if (!offset) {
            if (!(bytes[0] - 137)) {
                format = "png";
            }
            if (!(bytes[0] - 255)) {
                format = "jpeg";
            }
            if (!(bytes[0] - 71)) {
                format = "gif";
            }
        }
        full = bytes.length * !!format;
        offset = offset + bytes.length;
        var block = tail.concat(bytes);
        var count = block.length;
        var complete = !(offset - size);
        var text = [];
        var at = 0;
        while (Math.max(0, count - at - 2) + complete * Math.max(0, count - at)) {
            var a = block[at];
            var left = Math.max(0, count - at - 1);
            var b = 0;
            var c = 0;
            if (left) {
                b = block[at + 1];
            }
            if (Math.max(0, left - 1)) {
                c = block[at + 2];
            }
            var first = Math.floor(a / 4);
            var second = (a - first * 4) * 16 + Math.floor(b / 16);
            var third = (b - Math.floor(b / 16) * 16) * 4 + Math.floor(c / 64);
            var last = c - Math.floor(c / 64) * 64;
            var thirdText = "=";
            var lastText = "=";
            if (left) {
                thirdText = alphabet.charAt(third);
            }
            if (Math.max(0, left - 1)) {
                lastText = alphabet.charAt(last);
            }
            var added = text.push(alphabet.charAt(first) + alphabet.charAt(second) + thirdText + lastText);
            at = at + 3;
        }
        tail = block.slice(Math.min(at, count));
        var added = parts.push(text.join(""));
    }
    var closed = file.close();
    var result = false;
    if (full * !(offset - size)) {
        var encoded = parts.join("");
        var bitmap = flash.display.BitmapData.decodeImage(encoded);
        if (bitmap) {
            result = format + "|" + bitmap.width + "|" + bitmap.height + "|" + encoded;
        }
    }
    return result;
}


// EN: Copy decoded pixels through a captured variable. The worker's exit
// result is scalar. Acknowledgement retires the captured bitmap graph.
// RU: Скопировать пиксели через захваченную переменную. Результат выхода
// потока скалярный. Подтверждение освобождает граф BitmapData.
decodeDesktopSVGImage = function(encoded, done) {
    var bitmap = false;
    var accepted = false;
    var decode = asinc function(source) {
        var pixels = flash.display.BitmapData.decodeImage(source);
        var ready = [];
        var added = ready.push(pixels);
        bitmap = ready;
        while (bitmap) {
            var received = Async.wait();
        }
    };
    var changed = bitmap.onChangeVarAsinc(function(previous, current) {
        if (current) {
            accepted = true;
            bitmap = false;
            var delivered = done(current[0]);
        }
    });
    var task = decode(encoded);
    var stopped = task.onDone(function(reply) {
        var detached = bitmap.onChangeVarAsinc(null);
        if (!accepted) {
            var delivered = done(false);
        }
    });
    return task;
};
