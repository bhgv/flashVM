// Copyright (c) 2026 bhgv
// EN: Apply vector records within a bounded owner turn after curve preparation.
// RU: Рисовать векторные записи ограниченными порциями после подготовки кривых.

// EN: Wait for the worker or apply ready records in order. Delay is in milliseconds.
// RU: Дождаться потока либо обработать готовые записи по порядку. Задержка в миллисекундах.
function resumeDesktopVector() {
    var delay = 0;
    if (!desktopVectorCurves) {
        var reply = desktopVectorTask.poll();
        if (reply.done) {
            desktopVectorTask = false;
            if (reply.status + !reply.value) {
                desktopVectorFailed = true;
            } else {
                desktopVectorCurves = reply.value.split("|");
            }
        } else {
            delay = 2;
        }
    }
    if (desktopVectorCurves) {
        var budget = 48;
        while (budget * !desktopVectorFailed * desktopVectorNeed
            * !Math.max(0, desktopVectorPaintOffset + desktopVectorNeed - desktopVectorTotal)) {
            desktopVectorRecord = desktopVectorBuffer.substr(desktopVectorPaintOffset, desktopVectorNeed);
            desktopVectorPaintOffset = desktopVectorPaintOffset + desktopVectorNeed;
            desktopVectorDecoded = _root.decodeDesktopVectorRecord();
            budget = budget - 1;
        }
        if (budget * !desktopVectorFailed) {
            if (desktopVectorNeed + Math.abs(desktopVectorPaintOffset - desktopVectorTotal)
                + Math.abs(desktopVectorCurveAt - desktopVectorCurves.length)) {
                desktopVectorFailed = true;
            } else {
                desktopVectorFinished = _root.finishDesktopVector();
                desktopVectorCount = desktopVectorCount + 1;
                desktopVectorLastSource = desktopVectorBuffer;
                desktopVectorLastCurves = desktopVectorCurves;
                desktopVectorPending = false;
            }
        }
    }
    if (desktopVectorFailed + !desktopVectorPending) {
        desktopVectorBuffer = "";
        desktopVectorCurves = false;
        desktopVectorPending = false;
    }
    return delay;
}
