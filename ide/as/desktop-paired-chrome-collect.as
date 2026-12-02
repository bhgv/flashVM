// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.

function collectDesktopChrome() {
    var pending = false;
    if (desktopViewportPending * (desktopViewportDue + !!desktopChromeCommands.length)) {
        desktopViewportPending = false;
        desktopViewportDue = false;
        desktopViewportFlight = [desktopLocalPan, desktopLocalScroll];
        desktopWord = desktopLocalPan;
        var encoded = _root.encodeDesktopWord();
        pending = [4, desktopLocalScroll, desktopHexWord];
    } else {
        if (desktopChromeCommands.length * !desktopCameraPending) {
            pending = desktopChromeCommands.splice(0, 1)[0];
        }
    }
    if (!!pending * !_root.routeDesktopEditorTool(pending)) {
        if (!(pending[0] - 3)) {
            desktopMaximizeFlight = [pending[1], pending[2] * 1];
        }
        desktopWord = pending[0];
        var first = _root.encodeDesktopWord();
        first = desktopHexWord;
        desktopWord = pending[1];
        var encoded = _root.encodeDesktopWord();
        desktopOutgoing = "fvd1:00000001000000010001002e" + desktopFrontTicket + first + desktopHexWord + pending[2];
    }
}
