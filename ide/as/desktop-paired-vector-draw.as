// Copyright (c) 2026 bhgv
// EN: Paint ready vector panes and mirrors in bounded owner turns after EndView.
// RU: Рисовать готовые векторные панели и зеркала порциями после EndView.


// EN: Pick any ready pane. Finish its bounded drawing before reusing the cursor.
// RU: Выбрать любую готовую панель и закончить её отрисовку перед сменой курсора.
function resumeDesktopVector() {
    var delay = 0 - 1;
    var at = 0;
    while (!desktopVectorActive * !desktopVectorFailed * Math.max(0, desktopVectorJobs.length - at)) {
        var job = desktopVectorJobs[at];
        if (!job.painted * (!(!job.curves) + !(!job.reply))) {
            var started = _root.startDesktopVectorPaint(job);
        }
        at = at + 1;
    }
    if (!(!desktopVectorActive) * !desktopVectorFailed) {
        delay = 0;
        var budget = 48;
        while (budget * !desktopVectorFailed * desktopVectorNeed
            * !Math.max(0, desktopVectorPaintOffset + desktopVectorNeed - desktopVectorTotal)) {
            desktopVectorRecord = desktopVectorBuffer.substr(desktopVectorPaintOffset, desktopVectorNeed);
            desktopVectorPaintOffset = desktopVectorPaintOffset + desktopVectorNeed;
            var decoded = _root.decodeDesktopVectorRecord();
            budget = budget - 1;
        }
        if (budget * !desktopVectorFailed) {
            if (desktopVectorNeed + Math.abs(desktopVectorPaintOffset - desktopVectorTotal)
                + Math.abs(desktopVectorCurveAt - desktopVectorCurves.length)) {
                desktopVectorFailed = true;
            } else {
                var painted = _root.finishDesktopVector();
                var active = desktopVectorActive;
                active.painted = true;
                desktopVectorCount = desktopVectorCount + 1;
                desktopVectorNextCache[active.index] = [active.source, active.curves];
                desktopVectorActive = false;
                desktopVectorBuffer = "";
                desktopVectorCurves = false;
            }
        }
    }
    if (!desktopVectorFailed * !(desktopVectorCount - desktopVectorExpected)) {
        var mirrors = 4;
        while (mirrors * Math.max(0, desktopMirrorJobs.length - desktopMirrorIndex)) {
            var image = _root.paintDesktopMirrorPixels(desktopMirrorJobs[desktopMirrorIndex]);
            desktopMirrorIndex = desktopMirrorIndex + 1;
            mirrors = mirrors - 1;
            delay = 0;
        }
    }
    if (desktopVectorFailed + (!(desktopVectorCount - desktopVectorExpected)
        * !(desktopMirrorJobs.length - desktopMirrorIndex))) {
        var ended = _root.endDesktopScene();
        if (!desktopSceneEnded) {
            if (onDesktopRecord) {
                var observed = _root.onDesktopRecord();
            }
            delay = 0;
        }
    }
    return delay;
}
