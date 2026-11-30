// Copyright (c) 2026 bhgv
// EN: Discard an unfinished scene and cancel only its outstanding vector plans.
// RU: Снять незавершённый снимок и отменить только его незаконченные задачи геометрии.


// EN: Reset staging references without altering the currently displayed scene or its cache.
// RU: Сбросить ссылки сборки, сохраняя показанный снимок и его кэш.
function resetDesktopVectorScene() {
    var at = 0;
    while (Math.max(0, desktopVectorJobs.length - at)) {
        var job = desktopVectorJobs[at];
        if (job.task) {
            var cancelled = job.task.cancel();
        }
        at = at + 1;
    }
    desktopSceneEnded = false;
    desktopVectorReceive = false;
    desktopVectorRemaining = 0;
    desktopVectorActive = false;
    desktopVectorChunks = false;
    desktopVectorBuffer = "";
    desktopVectorCurves = false;
    desktopVectorPane = false;
    desktopVectorViewport = false;
    desktopVectorClip = false;
    desktopVectorPixels = false;
    desktopVectorJobs = [];
    desktopVectorNextCache = [];
    desktopMirrorJobs = [];
    desktopMirrorIndex = 0;
}
