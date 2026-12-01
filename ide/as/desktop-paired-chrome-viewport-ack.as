// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.

function acknowledgeDesktopViewport() {
    if (!(!desktopViewportFlight) * !desktopWire.substr(29, 8).indexOf(desktopFrontTicket)) {
        var moving = 0;
        if (desktopChromeCapture) {
            moving = !(desktopChromeCapture[0] - 2) + !(desktopChromeCapture[0] - 5);
        }
        desktopTableOwned = moving + Math.abs(desktopLocalPan - desktopViewportFlight[0]) +
            Math.abs(desktopLocalScroll - desktopViewportFlight[1]);
        desktopViewportFlight = false;
        desktopFrontTicket = desktopWire.substr(37, 8);
        desktopReady = true;
        desktopPresentation = desktopPresentation + 1;
        var published = hostInput.publishFrame(desktopPresentation);
    }
}
