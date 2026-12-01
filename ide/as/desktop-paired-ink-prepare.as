// Copyright (c) 2026 bhgv
// EN: Smooth a released brush stroke in copied page units on a detached thread.
// RU: Сгладить завершённый мазок в единицах листа в отдельном потоке.

asinc function prepareDesktopBrush(samples) {
    var timeAt = function(at) {
        return ("0x" + samples.substr(at + 5, 6)) * 1;
    };
    var last = samples.length - 11;
    var time = timeAt(last);
    var at = 11;
    var anchor = samples.substr(0, 5);
    while (Math.max(0, last - at) * Math.max(0, 40 - timeAt(at))) {
        at = at + 11;
    }
    while (Math.max(0, last - at) * !Math.max(0, timeAt(at) + 40 - time)) {
        var until = timeAt(at) + 40;
        var count = 0;
        var x = 0;
        var y = 0;
        while (Math.max(0, last - at) * Math.max(0, until - timeAt(at)) *
            !Math.max(0, timeAt(at) + 40 - time)) {
            var packed = ("0x" + samples.substr(at, 5)) * 1;
            var row = Math.floor(packed / 1001);
            x = x + packed - row * 1001;
            y = y + row;
            count = count + 1;
            at = at + 11;
        }
        var point = Math.round(x / count) + 1001 * Math.round(y / count);
        var word = "00000" + point.toString(16);
        anchor = anchor + word.substr(0 - 5);
    }
    return anchor + samples.substr(last, 5);
}
