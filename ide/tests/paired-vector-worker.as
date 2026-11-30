// Copyright (c) 2026 bhgv
// EN: Check that a vector view is published after detached curve preparation.
// RU: Проверить публикацию векторного снимка после вычисления кривых в отдельном потоке.

// EN: Close only after the actual staged vector pane becomes the acknowledged front scene.
// RU: Выйти только после публикации векторной панели в подтверждённом снимке.
function onDesktopRecord() {
    if (!desktopWire.indexOf("fvd1:00000007000000000001002300000030")) {
        if (!desktopFrontTicket.indexOf("00000030") * !(desktopVectorCount - 1)) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
        }
    }
}
