// Copyright (c) 2026 bhgv
// EN: Verify the desktop scene, Unicode edit and Save As on the stock paired player.
// RU: Проверить сцену desktop, правку Unicode и сохранение через парный плеер.


// EN: Observe one real scene record after the production renderer processes it.
// RU: Проверить запись сцены после её обработки штатным рендерером.
function onDesktopRecord() {
    if (!desktopStarted) {
        desktopStarted = true;
        desktopPhase = 0;
    }
    // EN: Advance Ctrl+Shift+S one acknowledged modifier at a time on the same view.
    // RU: Продвигать Ctrl+Shift+S по одному подтверждённому модификатору текущего вида.
    if (!desktopWire.indexOf("fvd1:00000007000000000001002d") &&
        desktopWire.substr(29, 8) == desktopFrontTicket) {
        desktopCompleted = desktopPhase;
        if (desktopCompleted == 2) {
            desktopPhase = 13;
            desktopOutgoing = "fvd1:000000040000000000000010000000010000000000000000";
        }
        if (desktopCompleted == 13) {
            desktopPhase = 3;
            desktopOutgoing = "fvd1:000000040000000000000053000000010000000000000000";
        }
        if (desktopCompleted == 14) {
            desktopPhase = 5;
            desktopOutgoing = "fvd1:000000040000000000000011000000000000000000000000";
        }
        if (desktopCompleted == 5) {
            desktopPhase = 4;
        }
    }
    var checkedPalette = _root.verifyPairedPalette();
    if (!desktopWire.indexOf("fvd1:000000070000000000010021")) {
        desktopEditor = false;
        desktopConsole = false;
        desktopHelp = false;
        desktopSecond = false;
        desktopChanged = false;
        desktopSaved = false;
        desktopFilenameField = false;
    }
    if (!desktopWire.indexOf("fvd1:000000070000000000010022")) {
        _root.observeDesktopPanes();
    }
    if (!desktopWire.indexOf("fvd1:000000070000000000010023")) {
        // Copy the phase before selection so one EndView advances at most once.
        // Проверять копию этапа, чтобы один EndView продвигал сценарий только один раз.
        desktopCompleted = desktopPhase;
        if (!desktopCompleted) {
            if (desktopEditor) {
                if (desktopConsole) {
                    if (desktopHelp) {
                        if (desktopSecond) {
                            // Mark the displayed scene and press Files at (929,20).
                            // Пометить показанную сцену и нажать Files в точке (929,20).
                            desktopFront._paletteProbe = true;
                            desktopPhase = 9;
                            desktopOutgoing = "fvd1:000000010000000100010024" + desktopFrontTicket
                                + "000003a100000014000000010000000e00000040ffffffff";
                        }
                    }
                }
            }
        }
        if (!(desktopCompleted - 8)) {
            if (!(desktopWidth - 860)) {
                desktopPhase = 1;
                desktopOutgoing = "fvd1:000000050000000000000000000000000000000000000000Яpaired";
            }
        }
        if (!(desktopCompleted - 1)) {
            if (desktopChanged) {
                desktopPhase = 2;
                desktopOutgoing = "fvd1:000000040000000000000011000000010000000000000000";
            }
        }
        if (!(desktopCompleted - 3)) {
            if (desktopFilenameField) {
                // EN: Headless presentation has no window to bind the actual file picker.
                // RU: При запуске без окна подключить штатный диалог выбора файла здесь.
                if (!desktopInputEnabled) {
                    _root.commitDesktopField();
                }
                desktopPhase = 14;
                desktopOutgoing = "fvd1:000000040000000000000010000000000000000000000000";
            }
        }
        if (desktopCompleted == 6 && desktopSaved && !desktopFilenameField) {
            desktopPhase = 15;
            desktopOutgoing = "fvd1:000000010000000100010025" + desktopFrontTicket + "000003c000000280";
        }
        if (desktopCompleted == 15 && desktopWidth == 960 && desktopHeight == 640 &&
            desktopSaved && !desktopFilenameField) {
            // EN: Quit after the restored layout acknowledges the saved file. Dirty shutdown would fail.
            // RU: Выйти после подтверждения сохранения в восстановленной раскладке. Черновик помешал бы выходу.
            desktopPhase = 7;
            var requestExit = function() {
                desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            };
            desktopExitQueued = Async.post(requestExit);
        }
    }
}
