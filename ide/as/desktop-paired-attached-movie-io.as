// Copyright (c) 2026 bhgv
// EN: Read copied MovieClip frames and send controls through the attached VFS.
// RU: Читать снимки MovieClip и передавать команды через подключённую VFS.


// EN: Read one bounded header and tree, and fetch pixels only for a new frame revision.
// RU: Прочитать ограниченный заголовок и дерево, брать пиксели только для нового растра.
asinc function readDesktopAttachedMovie(known, decode) {
    var file = vfs.open("/debug-target/.debug-movie");
    var block = file.read(160);
    var head = "";
    var at = 0;
    while (at < block.length && block[at] != 10) {
        head = head + String.fromCharCode(block[at]);
        at = at + 1;
    }
    var reply = "";
    var fields = head.split(" ");
    var width = fields[4] * 1;
    var height = fields[5] * 1;
    var length = fields[6] * 1;
    var packed = fields[7] * 1;
    var epoch = fields[0] * 1;
    var draw = epoch != known[0] || fields[3] != known[3];
    if (at < block.length && fields.length == 8 && width >= 0 && width <= 512 &&
        height >= 0 && height <= 512 && length >= 0 && length <= 1200000 && packed >= 0 && packed <= 1050000) {
        if (epoch == known[0] && fields[1] == known[1] && fields[2] == known[2] && !draw) {
            reply = "=";
        } else {
            var rows = block.slice(at + 1, at + 1 + length);
            var pixel = block.slice(at + 1 + length);
            var valid = true;
            while (valid && rows.length < length) {
                block = file.read(Math.min(2048, length - rows.length));
                valid = !!block.length;
                rows = rows.concat(block);
            }
            var body = decode(rows, String);
            if (valid && body.indexOf("k") == 0) {
                var parts = [];
                if (draw && width && height) {
                    var total = packed;
                    var got = pixel.length;
                    var added = parts.push(vfs.hexBytes(pixel));
                    while (valid && got < total) {
                        block = file.read(Math.min(2048, total - got));
                        valid = !!block.length;
                        added = parts.push(vfs.hexBytes(block));
                        got = got + block.length;
                    }
                    valid = valid && got == total;
                }
                if (valid) {
                    reply = head + "\n" + body.substr(1) + "\n\n" + parts.join("");
                }
            }
        }
    }
    var closed = file.close();
    return reply;
}


// EN: Write one complete view command to a fresh VFS fid and retire it.
// RU: Записать целую команду просмотра в новый fid VFS и закрыть его.
asinc function sendDesktopAttachedMovie(bytes) {
    var file = vfs.open("/debug-target/.debug-movie", "w");
    var written = file.write(bytes);
    var closed = file.close();
    return written == bytes.length;
}


// EN: Pull the next preview forward without interrupting an active read.
// RU: Ускорить следующий снимок, не прерывая текущего чтения.
refreshDesktopAttachedMovie = function(editor) {
    if (editor && !editor.closed) {
        if (editor.reading) {
            editor.sceneRefresh = true;
        } else {
            if (editor.movieTimer) {
                var timer = clearTimeout(editor.movieTimer);
                editor.movieTimer = false;
            }
            var queued = _root.wakeDesktopAttachedMovie(editor, 1);
        }
    }
};
