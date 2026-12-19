// Copyright (c) 2026 bhgv
// EN: Convert frame source between the source editor and the byte-exact SVG representation.
// RU: Преобразовывать исходник между текстовым редактором и точным байтовым форматом SVG.


// EN: Encode UTF-16 as strict UTF-8, leaving line endings untouched.
// RU: Кодировать UTF-16 в строгий UTF-8, сохраняя переводы строк.
desktopFrameTextBytes = function(text) {
    var bytes = [];
    var offset = 0;
    var valid = true;
    while (valid * Math.max(0, text.length - offset) * !Math.max(0, bytes.length - 8192)) {
        var point = text.charCodeAt(offset);
        offset = offset + 1;
        if (Math.max(0, point - 55295) * !Math.max(0, point - 57343)) {
            var tail = text.charCodeAt(offset);
            valid = !Math.max(0, point - 56319) * Math.max(0, text.length - offset) *
                Math.max(0, tail - 56319) * !Math.max(0, tail - 57343);
            point = 65536 + 1024 * (point - 55296) + tail - 56320;
            offset = offset + 1;
        }
        if (valid) {
            var second = Math.floor(point / 64);
            var last = 128 + point - 64 * second;
            if (!Math.max(0, point - 127)) {
                var added = bytes.push(point);
            } else {
                if (!Math.max(0, point - 2047)) {
                    var added = bytes.push(192 + second, last);
                } else {
                    var third = Math.floor(point / 4096);
                    var middle = 128 + second - 64 * third;
                    if (!Math.max(0, point - 65535)) {
                        var added = bytes.push(224 + third, middle, last);
                    } else {
                        var top = Math.floor(point / 262144);
                        var added = bytes.push(240 + top, 128 + third - 64 * top, middle, last);
                    }
                }
            }
        }
    }
    var result = false;
    if (valid) {
        result = bytes;
    }
    return result;
};


// EN: Decode one bounded buffer, rejecting overlong and non-scalar sequences.
// RU: Декодировать ограниченный буфер, отклоняя избыточные кодировки и несимвольные последовательности.
desktopFrameUTF8Text = function(bytes, strings) {
    var parts = [];
    var prefixes = [0, 192, 224, 240];
    var firstMin = [0, 194, 224, 240];
    var firstMax = [127, 223, 239, 244];
    var minimum = [0, 128, 2048, 65536];
    var offset = 0;
    var valid = true;
    while (valid && offset < bytes.length) {
        var lead = bytes[offset];
        offset = offset + 1;
        var tails = 0;
        if (lead >= 240) {
            tails = 3;
        } else {
            if (lead >= 224) {
                tails = 2;
            } else {
                if (lead >= 128) {
                    tails = 1;
                }
            }
        }
        var point = lead - prefixes[tails];
        valid = lead >= firstMin[tails] && lead <= firstMax[tails] && offset + tails <= bytes.length;
        var remaining = tails;
        while (valid && remaining > 0) {
            var tail = bytes[offset];
            valid = tail >= 128 && tail <= 191;
            point = 64 * point + tail - 128;
            offset = offset + 1;
            remaining = remaining - 1;
        }
        var surrogate = point >= 55296 && point <= 57343;
        valid = valid && point >= minimum[tails] && point <= 1114111 && !surrogate;
        if (valid) {
            if (point > 65535) {
                var scalar = point - 65536;
                var high = Math.floor(scalar / 1024);
                var added = parts.push(strings.fromCharCode(55296 + high, 56320 + scalar - 1024 * high));
            } else {
                var added = parts.push(strings.fromCharCode(point));
            }
        }
    }
    var result = "!";
    if (valid) {
        result = "k" + parts.join("");
    }
    return result;
};


// EN: Decode a copied snapshot away from the render thread.
// RU: Декодировать копию исходника вне потока отрисовки.
asinc function readDesktopFrameText(hex, bytesOf, decode) {
    return decode(bytesOf(hex), String);
}


// EN: Admit exact text to the same compiler as file import. Return a
// source and checked actions in hex, or an error. Empty text removes the action.
// RU: Передать точный текст компилятору импорта. Вернуть снимок hex или
// проверенные действия в hex или ошибку. Пустой текст удаляет действие кадра.
asinc function checkDesktopFrameText(text, bytesOf, compile, profile) {
    var result = "k";
    if (text.length) {
        var source = bytesOf(text);
        if (!profile) {
            profile = 2;
        }
        result = "!AS" + profile + " source contains an invalid Unicode character";
        if (source) {
            result = "!AS" + profile + " source exceeds 8192 UTF-8 bytes";
            if (!Math.max(0, source.length - 8192)) {
                var compiled = compile(vfs, String, source, false, 0, profile);
                result = "!" + compiled[1];
                if (compiled[0]) {
                    result = "k" + vfs.hexBytes(source) + "|" + vfs.hexBytes(compiled[0]);
                }
            }
        }
    }
    return result;
}
