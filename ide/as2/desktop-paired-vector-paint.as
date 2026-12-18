// Copyright (c) 2026 bhgv
// EN: Attach one ready copied plan to the hidden scene, using the VM owner.
// RU: Добавить готовый план к скрытому снимку у владельца VM.


// EN: Restore the per-pane drawing cursor only after its worker has completed.
// RU: Инициализировать курсор отрисовки панели после готовности её плана.
function startDesktopVectorPaint(job) {
    var reply = job.reply;
    if (reply) {
        if (reply.status + !reply.value) {
            desktopVectorFailed = true;
        } else {
            job.curves = reply.value.split("|");
        }
        job.reply = false;
    }
    if (job.curves) {
        desktopVectorActive = job;
        desktopVectorSlot = job.slot;
        desktopVectorRevision = job.revision;
        desktopVectorPane = job.pane;
        desktopVectorPaneWidth = job.width;
        desktopVectorPaneHeight = job.height;
        desktopVectorTotal = job.total;
        desktopVectorBuffer = job.source;
        desktopVectorCurves = job.curves;
        desktopVectorViewport = desktopVectorPane.createEmptyMovieClip("drawing", 8);
        desktopVectorClip = desktopVectorViewport.createEmptyMovieClip("paths", 1);
        desktopVectorCamera = "00000064000001f40000012c";
        desktopVectorZoom = 100;
        desktopVectorCenterX = 500;
        desktopVectorCenterY = 300;
        desktopVectorPaintOffset = 0;
        desktopVectorCurveAt = 1;
        desktopVectorStep = 0;
        desktopVectorNeed = 48;
    }
}
