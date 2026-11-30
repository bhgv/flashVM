// Copyright (c) 2026 bhgv
// EN: Publish each detached gesture result only to its own generation.
// RU: Опубликовать результат отделённого жеста только в его поколении.


// EN: Capture the worker's pane identity and generation as per-call parameters.
// RU: Сохранить идентификатор панели и поколение потока в параметрах вызова.
function watchDesktopGestureResult(worker, identity, generation) {
    var subscribed = worker.onDone(function(result) {
        if (identity) {
            if (!(desktopDragGeneration - generation)) {
                desktopDragResult = result;
            }
        } else {
            if (!(desktopResizeGeneration - generation)) {
                desktopResizeResult = result;
                desktopResizeTask = false;
            }
        }
    });
}
