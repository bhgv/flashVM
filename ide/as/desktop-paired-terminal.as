// Copyright (c) 2026 bhgv
// EN: Dispatch credited transport, ready geometry and input on the FlashVM owner.
// RU: Обрабатывать транспорт с кредитами, готовую геометрию и ввод у владельца FlashVM.

// EN: Drain ready work in order. Return a delay in milliseconds for pending local work,
// or -1 to await transport or native input. The host services the wire between batches.
// RU: Обработать доступные события по порядку. Вернуть задержку до локальной работы
// или -1 для ожидания транспорта или нативного ввода. Между порциями хост обслуживает сеть.
function onTerminalEvent() {
    var budget = 24;
    var delay = 0;
    var gesturePending = false;
    while (budget) {
        if (desktopVectorPending) {
            delay = _root.resumeDesktopVector();
            budget = 1;
        } else {
            if (!desktopOutgoing * desktopReady) {
                gesturePending = _root.collectDesktopGesture();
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
                    // The next wire grant wakes this owner.
                    // Очередная выдача кредита будит владельца.
                    delay = 0 - 1;
                    budget = 1;
                }
            } else {
                desktopWire = styxTerminal.recv(channel.NOWAIT);
                if (desktopWire) {
                    desktopApplied = _root.applyDesktopRecord();
                } else {
                    desktopPolled = 0;
                    if (desktopReady * desktopInputEnabled * !desktopDragWaiting) {
                        desktopPolled = _root.pollDesktopInput();
                    }
                    if (!desktopPolled) {
                        delay = 0 - 1;
                        if (gesturePending) {
                            delay = 1;
                        }
                        budget = 1;
                    }
                }
            }
        }
        budget = budget - 1;
    }
    return delay;
}
