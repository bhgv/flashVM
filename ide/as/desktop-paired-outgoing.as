// Copyright (c) 2026 bhgv
// EN: Admit completed desktop input in its original order.
// RU: Допускать завершённый ввод desktop в исходном порядке.


function prepareDesktopOutgoing() {
    if (!desktopOutgoing * desktopReady * !!desktopFieldOutgoing) {
        var field = _root.offerDesktopField();
    }
    if (!desktopOutgoing * desktopReady * !desktopEditorBarrier * !!desktopViewportPointer *
        !desktopViewportPending * !desktopViewportFlight) {
        desktopOutgoing = desktopViewportPointer.substr(0, 29) + desktopFrontTicket + desktopViewportPointer.substr(37);
        desktopViewportPointer = "";
    }
    if (!desktopOutgoing * desktopReady * !desktopEditorBarrier * !!desktopClipRetireWire) {
        desktopOutgoing = desktopClipRetireWire;
        desktopClipRetireWire = "";
    }
    if (!desktopOutgoing * desktopReady * !desktopEditorBarrier) {
        if (desktopEditorResume) {
            desktopOutgoing = desktopEditorResume;
        } else {
            var ink = _root.collectDesktopInk();
            if (!desktopOutgoing) {
                var collected = _root.collectDesktopGesture();
            }
            if (!desktopOutgoing * desktopLocalChrome) {
                var chrome = _root.collectDesktopChrome();
            }
            if (!desktopOutgoing * !!desktopEditorDeferred) {
                var key = desktopEditorDeferred;
                desktopEditorDeferred = false;
                var posted = _root.queueDesktopEditorKey(key[0], key[1], key[2], true);
            }
        }
    }
    if (!!desktopOutgoing * !desktopEditorResume * desktopInputEnabled) {
        if (_root.synchronizeDesktopEditorCommand(desktopOutgoing)) {
            desktopOutgoing = "";
        }
    }
}
