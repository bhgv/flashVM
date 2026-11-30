// Copyright (c) 2026 bhgv
// EN: Publish completed gesture messages on the event-loop owner in input order.
// RU: Опубликовать готовые сообщения жестов в порядке ввода у владельца цикла.


// EN: Only the current task for each gesture can publish. Return whether there
// is a released drag or pending resize awaiting a worker result.
// RU: Публиковать может только текущая задача жеста. Вернуть признак ожидания
// результата отпущенного переноса или изменения размеров.
function collectDesktopGesture() {
    var pending = false;
    var result = false;
    if (desktopDragWaiting) {
        result = desktopDragTask.poll();
        if (result.done) {
            desktopDragTask = false;
            desktopDragWaiting = false;
            if (!result.status) {
                desktopOutgoing = result.value;
            } else {
                var recovered = _root.recoverDesktopGesture(true);
            }
        } else {
            pending = true;
        }
    } else {
        if (desktopResizeTask) {
            result = desktopResizeTask.poll();
            if (result.done) {
                desktopResizeTask = false;
                if (!result.status) {
                    desktopOutgoing = result.value;
                } else {
                    var resized = _root.recoverDesktopGesture(false);
                }
            } else {
                pending = true;
            }
        }
    }
    return pending;
}
