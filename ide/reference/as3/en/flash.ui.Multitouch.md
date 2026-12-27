# flash.ui.Multitouch

[Русский](../ru/flash.ui.Multitouch.md)

Static class in FP10.1/SWF10. It stores an input-mode request per VM context and reports capabilities explicitly declared by the host. It does not poll physical devices. No public instance construction.

## Properties

- [inputMode](flash.ui.Multitouch.inputMode.md)
- [maxTouchPoints](flash.ui.Multitouch.maxTouchPoints.md)
- [supportsTouchEvents](flash.ui.Multitouch.supportsTouchEvents.md)
- [supportsGestureEvents](flash.ui.Multitouch.supportsGestureEvents.md)
- [supportedGestures](flash.ui.Multitouch.supportedGestures.md)

The initial inputMode is gesture. Explicit C contact delivery does not update the mouse pointer. The host reads the requested mode before routing real events; host gesture delivery uses the shared native event path; supportedGestures is a detached typed snapshot or null.

## Example

```actionscript
import flash.ui.Multitouch;
import flash.ui.MultitouchInputMode;

if (Multitouch.supportsTouchEvents) {
    Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;
}
trace(Multitouch.maxTouchPoints);
```

[Modes](flash.ui.MultitouchInputMode.md) · [Host API](../../../../flashVM/doc/AVM2_MULTITOUCH.md) · [Runnable example](../../../../flashVM/examples/actionscript/swf10_multitouch/README.md)
