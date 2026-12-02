// Copyright (c) 2026 bhgv
// EN: Reuse checked embedded image bytes as a DefineBitsJPEG2 payload in SWF 8.
// RU: Переносить проверенные встроенные изображения в DefineBitsJPEG2 для SWF 8.


// EN: Decode the bounded image once to verify content and dimensions before
// producing the original encoded bytes for the SWF character. Return false on error.
// RU: Проверить подлинное изображение и размеры перед копированием исходных байтов
// в ресурс SWF. При ошибке вернуть false.
desktopSWFImage = function(scalar, id, image, decoder) {
    var text = image[3];
    var checked = decoder.decodeImage(text);
    var body = false;
    if (!!checked * !(checked.width - image[1]) * !(checked.height - image[2])) {
        body = [];
        var encoded = scalar(body, id, 2);
        var alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        var at = 0;
        while (Math.max(0, text.length - at)) {
            var a = alphabet.indexOf(text.charAt(at));
            var b = alphabet.indexOf(text.charAt(at + 1));
            var c = alphabet.indexOf(text.charAt(at + 2));
            var d = alphabet.indexOf(text.charAt(at + 3));
            var high = Math.floor(b / 16);
            var wrote = body.push(a * 4 + high);
            if (!Math.max(0, 0 - c)) {
                var tail = Math.floor(c / 4);
                var wrote = body.push((b - high * 16) * 16 + tail);
                if (!Math.max(0, 0 - d)) {
                    var wrote = body.push((c - tail * 4) * 64 + d);
                }
            }
            at = at + 4;
        }
        var disposed = checked.dispose();
    }
    return body;
};
