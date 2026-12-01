// Copyright (c) 2026 bhgv
// EN: Check retained palette publication and retry over the real paired channel.
// RU: Проверить обновление и повторный запрос палитры через парный канал.


// EN: Observe the current record after the production renderer. Toggle Files on
// the same scene, then simulate rejecting one update and wait for a full view.
// RU: Проверить текущую запись после штатного рендерера. Открыть и закрыть Files
// на той же сцене, затем имитировать отклонение и дождаться полного снимка.
function verifyPairedPalette() {
    if (!desktopWire.indexOf("fvd1:00000007000000000001002b") * !(desktopPhase - 11)) {
        // Reject this update and require the production receiver to ask for a complete scene.
        // Отбросить обновление и проверить штатный запрос полного снимка.
        desktopPaletteUpdate.valid = false;
        desktopPhase = 12;
    }
    if (!desktopWire.indexOf("fvd1:000000070000000000010023")) {
        var palettePhase = desktopPhase;
        if (!(palettePhase - 9)) {
            var paletteLayer = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
            var shownPalette = paletteLayer.getInstanceAtDepth(desktopFrontPaletteDepth);
            if (desktopFront._paletteProbe * shownPalette.getChildDepthAtPoint(811, 100)) {
                desktopPhase = 10;
                desktopOutgoing = "fvd1:000000010000000100010024" + desktopFrontTicket
                    + "000003a100000044000000010000000e00000040ffffffff";
            }
        }
        if (!(palettePhase - 10)) {
            var paletteLayer = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
            var shownPalette = paletteLayer.getInstanceAtDepth(desktopFrontPaletteDepth);
            if (desktopFront._paletteProbe * !shownPalette.getChildDepthAtPoint(811, 100)) {
                desktopPhase = 11;
                desktopOutgoing = "fvd1:000000010000000100010024" + desktopFrontTicket
                    + "000003a100000044000000010000000e00000040ffffffff";
            }
        }
        if (!(palettePhase - 12) * desktopFront._paletteProbe) {
            desktopPaletteRetrySeen = !desktopOutgoing.indexOf("fvd1:00000001000000010001002b");
        }
        if (!(palettePhase - 12) * !desktopFront._paletteProbe * desktopPaletteRetrySeen) {
            var paletteLayer = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
            var shownPalette = paletteLayer.getInstanceAtDepth(desktopFrontPaletteDepth);
            if (shownPalette.getChildDepthAtPoint(811, 100)) {
                // Request a one-column viewport after the restored scene is complete.
                // Запросить одноколоночную компоновку после восстановления сцены.
                desktopPhase = 8;
                desktopOutgoing = "fvd1:000000010000000100010025" + desktopFrontTicket
                    + "0000035c0000026c";
            }
        }
    }
}
