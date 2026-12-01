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
        if (!(!desktopActiveDrag) + desktopDragQueue.length + desktopDropSnapshot) {
            var localGesture = _root.pollDesktopDrag(true);
        }
    }
    var budget = 24;
    if (desktopInputEnabled) {
        if (hostInput.get("dragKey")) {
            budget = 1;
        }
    }
    var delay = 0;
    while (budget) {
        if (desktopSceneEnded) {
            delay = _root.resumeDesktopVector();
            budget = 1;
        } else {
            if (!desktopOutgoing * desktopReady) {
                var collected = _root.collectDesktopGesture();
            }
            if (desktopOutgoing) {
                desktopAccepted = styxTerminal.send(desktopOutgoing, channel.NOWAIT);
                if (desktopAccepted) {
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
                } else {
                    desktopPolled = 0;
                    if (desktopInputEnabled) {
                        if (desktopReady * !desktopDragQueue.length * !desktopResizePending) {
                            desktopPolled = _root.pollDesktopInput(false);
                        } else {
                            if (!(!desktopActiveDrag) + desktopDragQueue.length) {
                                desktopPolled = _root.pollDesktopDrag(true);
                            }
                        }
                    }
                    if (!desktopPolled) {
                        if (desktopDropRefresh * desktopReady * !desktopDragQueue.length *
                            !desktopResizePending * !desktopActiveDrag) {
                            desktopDropRefresh = false;
                            desktopDropSnapshot = true;
                            desktopOutgoing = "fvd1:00000001000000010001002c000000000000000000000000";
                        } else {
                            delay = 0 - 1;
                            budget = 1;
                        }
                    }
                }
            }
        }
        budget = budget - 1;
    }
    return delay;
}
