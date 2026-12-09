// Copyright (c) 2026 bhgv
// EN: Dispatch credited transport, ready geometry and input on the FlashVM owner.
// RU: Обрабатывать транспорт с кредитами, готовую геометрию и ввод у владельца FlashVM.

// EN: Drain ready work in order. Return a delay in milliseconds for pending local work,
// or -1 to await transport or native input. The host services the wire between batches.
// RU: Обработать доступные события по порядку. Вернуть задержку до локальной работы
// или -1 для ожидания транспорта или нативного ввода. Между порциями хост обслуживает сеть.
function onTerminalEvent() {
    if (desktopInputEnabled * desktopFrontWidth) {
        var editorKeys = _root.drainDesktopEditorKeys();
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
            var prepared = _root.prepareDesktopOutgoing();
            if (desktopOutgoing) {
                desktopAccepted = styxTerminal.send(desktopOutgoing, Channel.NOWAIT);
                if (desktopAccepted) {
                    var layout = _root.trackDesktopLayoutRequest();
                    if (!desktopEditorResume.indexOf(desktopOutgoing)) {
                        desktopEditorResume = "";
                    }
                    desktopOutgoing = "";
                    desktopReady = false;
                    if (desktopInkSending) {
                        desktopInkFragmentAdvanced = _root.advanceDesktopInkSend();
                    }
                } else {
                    // EN: The peer may be publishing before it grants another send credit.
                    // RU: Перед новым кредитом отправки партнёр может публиковать свои данные.
                    desktopWire = styxTerminal.recv(Channel.NOWAIT);
                    delay = !!desktopWire - 1;
                    if (desktopWire) {
                        desktopApplied = _root.applyDesktopRecord();
                    } else {
                        if (desktopInputEnabled * (!(!desktopActiveDrag) + desktopDragQueue.length)) {
                            if (_root.pollDesktopDrag(true)) {
                                delay = 0;
                            }
                        }
                    }
                    budget = 1;
                }
            } else {
                desktopWire = styxTerminal.recv(Channel.NOWAIT);
                if (desktopWire) {
                    desktopApplied = _root.applyDesktopRecord();
                    if (desktopItemBatch) {
                        budget = 1;
                    }
                } else {
                    desktopPolled = 0;
                    if (desktopInputEnabled) {
                        desktopSVGWaiting = false;
                        desktopPolled = _root.pollDesktopDrag(true);
                        if (!desktopPolled * desktopReady * !desktopEditorBarrier * !desktopDragQueue.length * !desktopResizePending *
                            !desktopInkPreparing * !desktopMenuPending * !desktopCameraPending * !desktopSVGWaiting *
                            !desktopViewportPointer) {
                            desktopPolled = _root.pollDesktopInput(false);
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
    delay = _root.desktopWatchPageDelay(delay);
    if (desktopInputEnabled && hostInput.readCrashReport) {
        var report = _root.pollDesktopCrashReport();
        if (delay < 0 || delay > 1200) {
            delay = 1200;
        }
    }
    return delay;
}
