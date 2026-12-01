// Copyright (c) 2026 bhgv
// EN: Stage the finished stroke when the terminal next accepts a record.
// RU: Подготовить завершённый штрих, когда терминал примет следующую запись.

function collectDesktopInk() {
    var ink = desktopInkPreparing;
    if (!(!ink) * ink.ready * !desktopOutgoing * desktopReady) {
        if (ink.points) {
            desktopInkPoints = ink.points;
            desktopInkCount = ink.points.length / 5;
            desktopInkStride = 5;
            desktopInkFormat = "";
        }
        if (ink.outline) {
            desktopInkPoints = ink.outline;
            desktopInkCount = ink.outline.length;
            desktopInkStride = 1;
            desktopInkFormat = "v";
        }
        desktopInkPreparing = false;
        desktopInkSending = true;
        desktopInkSent = 0;
        desktopReady = false;
        var queued = _root.queueDesktopInkSend();
    }
}
