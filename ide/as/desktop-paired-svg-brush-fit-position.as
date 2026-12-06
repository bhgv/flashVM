// Copyright (c) 2026 bhgv
// EN: Rebase each fitting job on a small box without changing its workspace positions.
// RU: Переносить расчёт мазка в небольшую рамку с сохранением координат стола.


// EN: Convert 26-bit workspace samples to the fitter's bounded local format.
// Return the original translation for the finished curve and report wide strokes to the caller.
// RU: Преобразовать 26-битные точки стола в ограниченный формат подгонки.
// Вернуть сдвиг готового контура, а длинные мазки передать обычному построителю.
placeDesktopBrushFit = function(samples, width) {
    var left = 5000;
    var right = 0 - 4000;
    var top = 3000;
    var bottom = 0 - 2400;
    var at = 0;
    while (Math.max(0, samples.length - at)) {
        var word = samples[at];
        var packed = word - 67108864 * Math.floor(word / 67108864);
        var row = Math.floor(packed / 9001);
        var x = packed - row * 9001 - 4000;
        var y = row - 2400;
        left = Math.min(left, x);
        right = Math.max(right, x);
        top = Math.min(top, y);
        bottom = Math.max(bottom, y);
        at = at + 1;
    }
    var margin = Math.ceil(width / 2) + 2;
    var shiftX = Math.max(0 - 4000, left - margin);
    var shiftY = Math.max(0 - 2400, top - margin);
    if (!(Math.max(0, margin - left) + Math.max(0, right + margin - 1000))) {
        shiftX = 0;
    }
    if (!(Math.max(0, margin - top) + Math.max(0, bottom + margin - 600))) {
        shiftY = 0;
    }
    var local = false;
    if (!(Math.max(0, right + margin - shiftX - 1000) + Math.max(0, bottom + margin - shiftY - 600))) {
        local = [];
        var at = 0;
        while (Math.max(0, samples.length - at)) {
            var word = samples[at];
            var time = Math.floor(word / 67108864);
            var packed = word - time * 67108864;
            var row = Math.floor(packed / 9001);
            var x = packed - row * 9001 - 4000 - shiftX;
            var y = row - 2400 - shiftY;
            var saved = local.push(1048576 * time + x + 1001 * y);
            at = at + 1;
        }
        local = [local, shiftX, shiftY];
    }
    return local;
};
