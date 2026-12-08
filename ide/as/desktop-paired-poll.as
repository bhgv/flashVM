// Copyright (c) 2026 bhgv
// EN: Pull one event from the head of the window's ordered input queue.
// RU: Снять одно событие из головы упорядоченной очереди ввода окна.


// EN: A geometry-independent turn accepts only a native resize at the head.
// RU: Независимый от геометрии проход принимает только изменение размера в голове.
function pollDesktopInput(resizeOnly) {
    if (resizeOnly) {
        desktopInputKind = hostInput.take(7);
    } else {
        if (desktopInkClip) {
            desktopInputKind = hostInput.take();
        } else {
            desktopInputKind = hostInput.take(false);
        }
    }
    if (desktopInputKind * (desktopInputKind - 2) * !(!desktopInkClip)) {
        desktopInkDiscarded = _root.discardDesktopInk();
        desktopInkPresented = _root.publishDesktopInk();
    }
    if (!(desktopInputKind - 1)) {
        var editor = _root.activeDesktopEditor();
        var code = hostInput.get("code");
        var phase = hostInput.get("phase");
        var control = hostInput.get("control");
        if (!(code - 13) * phase * !!desktopFront.getInstanceAtDepth(7).item57) {
            desktopEditorInputHeld = true;
        }
        if (!_root.dispatchDesktopFocusedKey(1, code, phase, "", control)) {
            var posted = _root.queueDesktopEditorKey(code, phase, control,
                !!editor + !!_root.activeDesktopShell() + !!_root.activeDesktopSVG());
        }
    }
    if (!(desktopInputKind - 2)) {
        desktopPointerPhase = hostInput.get("phase");
        desktopPointerCode = hostInput.get("code");
        desktopPointerTime = hostInput.get("timeMs");
        if (desktopClipHold) {
            var observed = _root.observeDesktopClipHold(2, desktopPointerCode, desktopPointerPhase,
                hostInput.get("x"), hostInput.get("y"));
        }
        if (!(desktopPointerCode - 2)) {
            desktopPointerCode = 7;
        }
        if (!(desktopPointerPhase - 1)) {
            desktopPointerPhase = 2;
        } else {
            if (!(desktopPointerPhase - 2)) {
                desktopPointerPhase = 1;
            }
        }
        if (desktopPointerCode * (desktopPointerCode - 4)) {
            desktopPointerSent = _root.sendDesktopPointer();
        }
    }
    if (!(desktopInputKind - 3)) {
        desktopPointerCode = 5;
        desktopWheel = hostInput.get("wheel");
        desktopWheelMagnitude = Math.abs(desktopWheel);
        if (!(desktopWheel - desktopWheelMagnitude)) {
            desktopPointerCode = 4;
        }
        desktopPointerPhase = 1;
        desktopWheelControl = hostInput.get("control");
        if (desktopWheelControl) {
            desktopPointerCode = desktopPointerCode + 4;
        } else {
            desktopWheelSteps = Math.floor(desktopWheelMagnitude / 3);
            desktopWheelSteps = Math.min(16, desktopWheelSteps);
            desktopWheelMinimum = Math.max(2, desktopWheelSteps);
            if (!(desktopWheelMinimum - desktopWheelSteps)) {
                desktopPointerPhase = 16 + desktopWheelSteps;
            }
        }
        desktopPointerSent = _root.sendDesktopPointer();
    }
    if (!(desktopInputKind - 4)) {
        desktopTyped = hostInput.get("text");
        if (!!desktopTyped * !_root.dispatchDesktopFocusedKey(4, 0, 0, desktopTyped, false)) {
            desktopOutgoing = "fvd1:000000050000000000000000000000000000000000000000" + desktopTyped;
        }
    }
    if (!(desktopInputKind - 5)) {
        var hold = _root.cancelDesktopClipHold();
        var heldCode = _root.observeDesktopCodeHold(5, 0, 0, 0, 0);
        desktopCodeScroll = false;
        desktopSourceScroll = false;
        desktopContentPan = false;
        desktopNotePointer = false;
        desktopDisplayDrag = false;
        desktopWatchPress = false;
        var resized = _root.cancelDesktopWindowResize();
        desktopClipPointer = false;
        desktopEditorShift = false;
        desktopEditorPointer = false;
        var held = desktopScenePaletteContact;
        var cleared = _root.cancelDesktopSVGKeyDrag(held[0], held);
        desktopScenePaletteContact = false;
        desktopWord = hostInput.get("phase");
        desktopEncoded = _root.encodeDesktopWord();
        desktopOutgoing = "fvd1:000000060000000000000000" + desktopHexWord + "0000000000000000";
    }
    if (!(desktopInputKind - 6)) {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
    if (!(desktopInputKind - 8)) {
        if (desktopClipHold) {
            var observed = _root.observeDesktopClipHold(8, hostInput.get("code"), hostInput.get("phase"), 0, 0);
        }
        desktopGestureRouted = _root.routeDesktopTouch();
    }
    if (!(desktopInputKind - 7)) {
        var resize = _root.prepareDesktopResize(hostInput.get("x"), hostInput.get("y"));
    }
    return desktopInputKind;
}
