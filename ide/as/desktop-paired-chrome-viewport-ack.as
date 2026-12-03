// Copyright (c) 2026 bhgv
// EN: Install the local desktop controllers over the committed scene.
// RU: Подключить локальные контроллеры к показанной сцене.

function acknowledgeDesktopViewport() {
    var focus = desktopFocusFlight;
    var slot = ("0x" + desktopWire.substr(45, 8)) * 1;
    if (!!focus * !(slot - focus[1]) * !desktopWire.substr(29, 8).indexOf(focus[0])) {
        desktopFocusFlight = false;
        desktopFrontTicket = desktopWire.substr(37, 8);
        desktopReady = true;
    }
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
    }
}
