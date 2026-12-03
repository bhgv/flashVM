// Copyright (c) 2026 bhgv
// EN: Smooth a released brush stroke in copied page units on a detached thread.
// RU: Сгладить завершённый мазок в единицах листа в отдельном потоке.

// EN: Average interior 40 ms windows of timed page points, retaining both ends.
// Accept the legacy wire records or the local SVG worker's packed numbers.
// RU: Усреднить внутренние окна 40 мс, сохранив концы. Принимать старые
// записи протокола или упакованные числа локального SVG-потока.
smoothDesktopBrush = function(samples) {
    var unit = 1048576;
    if (!samples.push) {
        var records = [];
        var offset = 0;
        while (Math.max(0, samples.length - offset)) {
            var point = ("0x" + samples.substr(offset, 5)) * 1;
            var time = ("0x" + samples.substr(offset + 5, 6)) * 1;
            var added = records.push(unit * time + point);
            offset = offset + 11;
        }
        samples = records;
    }
    var word = function(point) {
        var hex = "00000" + point.toString(16);
        return hex.substr(0 - 5);
    };
    var last = samples.length - 1;
    var time = Math.floor(samples[last] / unit);
    var at = 1;
    var elapsed = Math.floor(samples[at] / unit);
    var anchors = [word(samples[0] - unit * Math.floor(samples[0] / unit))];
    while (Math.max(0, last - at) * Math.max(0, 40 - elapsed)) {
        at = at + 1;
        elapsed = Math.floor(samples[at] / unit);
    }
    while (Math.max(0, last - at) * !Math.max(0, elapsed + 40 - time)) {
        var until = elapsed + 40;
        var count = 0;
        var x = 0;
        var y = 0;
        while (Math.max(0, last - at) * Math.max(0, until - elapsed) * !Math.max(0, elapsed + 40 - time)) {
            var packed = samples[at] - unit * elapsed;
            var row = Math.floor(packed / 1001);
            x = x + packed - row * 1001;
            y = y + row;
            count = count + 1;
            at = at + 1;
            elapsed = Math.floor(samples[at] / unit);
        }
        var point = Math.round(x / count) + 1001 * Math.round(y / count);
        var added = anchors.push(word(point));
    }
    var added = anchors.push(word(samples[last] - unit * time));
    return anchors.join("");
};
