// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.


// EN: Send the next viewport or menu request once the local editor has handled its own tools.
// RU: Отправить следующий запрос вида или меню после обработки локальных команд редактора.
function collectDesktopChrome() {
    var pending = false;
    if (desktopViewportPending && (desktopViewportDue || desktopChromeCommands.length)) {
        desktopViewportPending = false;
        desktopViewportDue = false;
        desktopViewportFlight = [desktopLocalPan, desktopLocalScroll];
        desktopWord = desktopLocalPan;
        var encoded = _root.encodeDesktopWord();
        pending = [4, desktopLocalScroll, desktopHexWord];
    } else {
        if (desktopChromeCommands.length && !desktopCameraPending) {
            pending = desktopChromeCommands.splice(0, 1)[0];
        }
    }
    if (pending && !_root.routeDesktopEditorTool(pending)) {
        if (pending[0] == 3) {
            desktopMaximizeFlight = [pending[1], pending[2] * 1];
        }
        if (pending[0] == 5) {
            desktopFocusFlight = [desktopFrontTicket, pending[1]];
        }
        desktopWord = pending[0];
        var first = _root.encodeDesktopWord();
        first = desktopHexWord;
        desktopWord = pending[1];
        var encoded = _root.encodeDesktopWord();
        var body = pending[2];
        var watch = desktopWatch;
        // EN/RU: Continue the visible Dis stop / продолжить с показанной остановки Dis.
        if (pending[0] == 1 && pending[1] == 40 && !body && watch.disRoot && watch.ready && watch.disStop) {
            body = "stop " + watch.disStop;
        }
        desktopOutgoing = "fvd1:00000001000000010001002e" + desktopFrontTicket + first + desktopHexWord + body;
        if (pending[0] == 9 && pending[1] == 7) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
}


// EN: Raise an already visible pane locally and send only its focus identity.
// RU: Поднять видимое окно локально и передать только ID фокуса.
function mirrorDesktopLocalFocus(pane, slot) {
    if (!pane._desktopWindowRoot && pane._parent._desktopWindowRoot) {
        pane = pane._parent;
    }
    desktopLocalActive = pane._desktopWindowRoot;
    var raised = _root.raiseDesktopWindow(pane, false);
    var shown = _root.presentDesktopEditor();
    var queued = desktopChromeCommands.push([5, slot, ""]);
}
