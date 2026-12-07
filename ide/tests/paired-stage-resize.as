// Copyright (c) 2026 bhgv
// EN: Observe the real IDE client area before and after the SDL MDI fixture resizes it.
// RU: Проверить клиентскую область IDE до и после изменения окна в тесте SDL MDI.

var pairedStageMode = Stage.scaleMode;
var pairedStageAlign = Stage.align;
if (!pairedStageMode.indexOf("noScale") * !(pairedStageMode.length - 7)) {
    if (!pairedStageAlign.indexOf("TL") * !(pairedStageAlign.length - 2)) {
        if (!(Math.abs(Stage.width - 960) + Math.abs(Stage.height - 640))) {
            trace("PASS Stage reports the initial IDE client area");
        }
    }
}

var pairedStageObserver = new Object();
pairedStageObserver.onResize = function() {
    if (!(Math.abs(Stage.width - 860) + Math.abs(Stage.height - 620))) {
        Stage.removeListener(pairedStageObserver);
        trace("PASS Stage.onResize observed the 860x620 client area");
    }
};
Stage.addListener(pairedStageObserver);

// EN: Exit through the typed desktop channel once Dis commits the resized viewport.
// RU: Завершить работу через типизированный канал после подтверждения размера сценой Dis.
function onDesktopRecord() {
    if (!pairedStageAcknowledged) {
        if (!(Math.abs(desktopFrontWidth - 860) + Math.abs(desktopFrontHeight - 620))) {
            if (!(Math.abs(Stage.width - desktopFrontWidth) + Math.abs(Stage.height - desktopFrontHeight))) {
                pairedStageAcknowledged = true;
                trace("PASS Stage matches the acknowledged IDE viewport");
                desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            }
        }
    }
}
