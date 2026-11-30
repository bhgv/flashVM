// Copyright (c) 2026 bhgv
// EN: Publish completed gesture messages on the event-loop owner in input order.
// RU: Опубликовать готовые сообщения жестов в порядке ввода у владельца цикла.


// EN: Submit the current generation's completed snapshot when the wire is ready.
// RU: Отправить готовый снимок текущего поколения, когда канал готов.
function collectDesktopGesture() {
    if (desktopDragWaiting * !(!desktopDragResult)) {
        if (!desktopDragResult.status) {
            desktopOutgoing = desktopDragResult.value;
        } else {
            var recovered = _root.recoverDesktopGesture(true);
        }
        desktopDragTask = false;
        desktopDragResult = false;
        desktopDragWaiting = false;
    } else {
        if (!desktopDragWaiting * !(!desktopResizeResult)) {
            if (!desktopResizeResult.status) {
                desktopOutgoing = desktopResizeResult.value;
            } else {
                var resized = _root.recoverDesktopGesture(false);
            }
            desktopResizeTask = false;
            desktopResizeResult = false;
        }
    }
}
