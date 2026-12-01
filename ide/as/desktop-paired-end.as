// Copyright (c) 2026 bhgv
// EN: Publish the matched scene, its hit map and its acknowledged dimensions.
// RU: Опубликовать согласованный снимок, карту попаданий и подтверждённые размеры.


// EN: Commit one EndView with matching ticket and descriptor count.
// RU: Принять EndView с совпадающими билетом и числом записей.
function endDesktopScene() {
    if (desktopOpen) {
        desktopRecordTicket = desktopWire.substr(29, 8);
        if (!desktopRecordTicket.indexOf(desktopTicket)) {
            desktopVectorExpected = ("0x" + desktopWire.substr(37, 8)) * 1;
            var valid = desktopExpected * !(desktopSeen - desktopExpected) * !desktopVectorFailed
                * !desktopVectorRemaining * !(desktopVectorJobs.length - desktopVectorExpected);
            if (valid) {
                if (!(!desktopActiveDrag) + Math.abs(desktopVectorCount - desktopVectorExpected)
                    + Math.abs(desktopMirrorIndex - desktopMirrorJobs.length)) {
                    desktopSceneEnded = true;
                } else {
                    var committed = _root.commitDesktopScene();
                }
            }
            if (!valid + !desktopSceneEnded) {
                desktopOpen = false;
                var reset = _root.resetDesktopVectorScene();
            }
        }
    }
}
