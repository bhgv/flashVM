// Copyright (c) 2026 bhgv
// EN: Dispatch credited transport, ready geometry and input on the FlashVM owner.
// RU: Обрабатывать транспорт с кредитами, готовую геометрию и ввод у владельца FlashVM.

// EN: Drain ready work in order. Return a delay in milliseconds for pending local work,
// or -1 to await transport or native input. The host services the wire between batches.
// RU: Обработать доступные события по порядку. Вернуть задержку до локальной работы
// или -1 для ожидания транспорта или нативного ввода. Между порциями хост обслуживает сеть.
function onTerminalEvent() {
    if (desktopInputEnabled * desktopFrontWidth) {
        var resize = hostInput.take(7);
        if (resize) {
            var prepared = _root.prepareDesktopResize(hostInput.get("x"), hostInput.get("y"));
        }
        if (!(!desktopActiveDrag) * !hostInput.get("dragKey")) {
            desktopActiveDrag = false;
        }
        if (!(!desktopActiveDrag)) {
            var localGesture = _root.pollDesktopDrag(true);
        }
        if (desktopAtlasDue * !hostInput.get("dragKey")) {
            var overview = _root.refreshDesktopAtlas();
        }
        if (desktopLocalChrome) {
            if (_root.replayDesktopMaximize()) {
                desktopPresentation = desktopPresentation + 1;
                var maximized = hostInput.publishFrame(desktopPresentation);
            }
        }
    }
    var budget = 24;
    if (desktopInputEnabled) {
        if (hostInput.get("dragKey")) {
            budget = 1;
        }
    }
    var delay = 0;
    if (desktopActiveDrag) {
        budget = 0;
        delay = 0 - 1;
    }
    if (budget * !(!desktopItemBatch)) {
        var item = _root.stepDesktopItemBatch();
        budget = 0;
    }
    while (budget) {
        if (desktopSceneEnded) {
            delay = _root.resumeDesktopVector();
            budget = 1;
        } else {
            if (!desktopOutgoing * desktopReady) {
                var ink = _root.collectDesktopInk();
                if (!desktopOutgoing) {
                    var collected = _root.collectDesktopGesture();
                }
                if (!desktopOutgoing * desktopLocalChrome) {
                    var chrome = _root.collectDesktopChrome();
                }
            }
            if (desktopOutgoing) {
                desktopAccepted = styxTerminal.send(desktopOutgoing, channel.NOWAIT);
                if (desktopAccepted) {
                    var layout = _root.trackDesktopLayoutRequest();
                    desktopOutgoing = "";
                    desktopReady = false;
                    if (desktopInkSending) {
                        desktopInkFragmentAdvanced = _root.advanceDesktopInkSend();
                    }
                } else {
                    delay = 0 - 1;
                    if (desktopInputEnabled * (!(!desktopActiveDrag) + desktopDragQueue.length)) {
                        if (_root.pollDesktopDrag(true)) {
                            delay = 0;
                        }
                    }
                    budget = 1;
                }
            } else {
                desktopWire = styxTerminal.recv(channel.NOWAIT);
                if (desktopWire) {
                    desktopApplied = _root.applyDesktopRecord();
                    if (desktopItemBatch) {
                        budget = 1;
                    }
                } else {
                    desktopPolled = 0;
                    if (desktopInputEnabled) {
                        if (desktopReady * !desktopDragQueue.length * !desktopResizePending *
                            !desktopInkPreparing * !desktopMenuPending * !desktopCameraPending) {
                            desktopPolled = _root.pollDesktopInput(false);
                        } else {
                            if (!(!desktopActiveDrag) + desktopDragQueue.length) {
                                desktopPolled = _root.pollDesktopDrag(true);
                            }
                        }
                    }
                    if (!desktopPolled) {
                        delay = 0 - 1;
                        budget = 1;
                    }
                }
            }
        }
        budget = budget - 1;
    }
    return delay;
}
