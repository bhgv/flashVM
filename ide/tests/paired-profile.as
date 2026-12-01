// Copyright (c) 2026 bhgv
// EN: Open the real desktop profiler and wait for its asynchronous snapshot.
// RU: Открыть штатную панель профиля и дождаться асинхронного снимка.


// EN: Drive the visible Debug button and Profile entry through their actual tickets.
// RU: Нажать видимые кнопку Debug и пункт Profile по их настоящим билетам.
function onDesktopRecord() {
    if (!desktopWire.indexOf("fvd1:000000070000000000010021")) {
        profilePaneSeen = false;
    }
    if (!desktopWire.indexOf("fvd1:000000070000000000010022")) {
        var profileCaption = desktopWire.substr(125);
        if (!profileCaption.indexOf("Debug: profile\nFlashVM running")) {
            profilePaneSeen = (profileCaption.indexOf("Owner CPU ") + 1)
                * (profileCaption.indexOf("Completed sites ") + 1);
        }
    }
    if (!desktopWire.indexOf("fvd1:000000070000000000010023")) {
        var profilePhase = profileTestPhase;
        if (!profilePhase) {
            profileTestPhase = 1;
            desktopOutgoing = "fvd1:000000010000000100010024" + desktopFrontTicket
                + "000003a1000000c4000000010000000e0000002dffffffff";
        }
        if (!(profilePhase - 1)) {
            var profilePalette = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
            var profileMenu = profilePalette.getInstanceAtDepth(desktopFrontPaletteDepth);
            if (profileMenu.getChildDepthAtPoint(805, 290)) {
                profileTestPhase = 2;
                desktopOutgoing = "fvd1:000000010000000100010024" + desktopFrontTicket
                    + "0000032500000122000000010000000100000052ffffffff";
            }
        }
        if (!(profilePhase - 2) * profilePaneSeen) {
            profileTestPhase = 3;
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
}
