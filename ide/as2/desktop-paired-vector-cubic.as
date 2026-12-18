// Copyright (c) 2026 bhgv
// EN: Append cubic samples prepared by the vector worker to the staged MovieClip.
// RU: Добавить точки кубической кривой, вычисленные потоком, в скрытый MovieClip.

// EN: Validate the second control point and draw the sixteen ordered fixed-point samples.
// RU: Проверить вторую управляющую точку и нарисовать шестнадцать готовых точек.
function paintDesktopVectorCubic() {
    var x = ("0x" + desktopVectorRecord.substr(40, 8)) * 1;
    var y = ("0x" + desktopVectorRecord.substr(48, 8)) * 1;
    if (Math.max(0, x - 1000) + Math.max(0, y - 600)
        + Math.max(0, desktopVectorCurveAt + 1 - desktopVectorCurves.length)) {
        desktopVectorFailed = true;
    } else {
        var samples = desktopVectorCurves[desktopVectorCurveAt].split(",");
        var at = 1;
        while (Math.max(0, samples.length - at)) {
            desktopPaint = desktopVectorClip.lineTo(samples[at] / 4096, samples[at + 1] / 4096);
            at = at + 2;
        }
        desktopVectorCurveAt = desktopVectorCurveAt + 1;
    }
}
