// Copyright (c) 2026 bhgv
// EN: Store one logical point and its elapsed pointer time.
// RU: Хранить логическую точку и время указателя с начала мазка.


// EN: Append a page point and six hex digits of nondecreasing elapsed milliseconds.
// RU: Добавить точку листа и шесть цифр неубывающего времени в миллисекундах.
function appendDesktopInkSample() {
    desktopInkLastPoint = desktopPointerOffset;
    desktopInkDelta = desktopPointerTime - desktopInkStartTime;
    desktopInkClockRange = 65536 * 65536;
    desktopInkDelta = desktopInkDelta - desktopInkClockRange * Math.floor(desktopInkDelta / desktopInkClockRange);
    desktopInkElapsed = Math.max(desktopInkElapsed, Math.min(16777215, desktopInkDelta));
    if (desktopInkPane._desktopVector) {
        // EN/RU: Timestamp above the 26-bit workspace point / Время над 26 битами точки стола.
        var stored = desktopInkSamples.push(67108864 * desktopInkElapsed + desktopInkLastPoint);
    } else {
        var point = "00000" + desktopInkLastPoint.toString(16);
        var time = "000000" + desktopInkElapsed.toString(16);
        var stored = desktopInkSamples.push(point.substr(0 - 5) + time.substr(0 - 6));
    }
    desktopInkCount = desktopInkCount + 1;
}
