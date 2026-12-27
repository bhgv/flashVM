# Player 10.1 script-created gesture events (R09)

[Русский](AVM2_GESTURE_EVENTS.ru.md) · [Multitouch](AVM2_MULTITOUCH.md) ·
[TouchEvent](AVM2_TOUCH_EVENT.md) ·
[AS3 tutorial](../examples/actionscript/swf10_gesture_events/README.md)

Select the FP10.1 API profile before loading SWF 10. The shared native event
dispatcher accepts GestureEvent, TransformGestureEvent and
PressAndTapGestureEvent. The two concrete subclasses inherit GestureEvent,
which inherits Event. GesturePhase supplies ALL, BEGIN, UPDATE and END
as the strings all, begin, update and end.

| Event class | Own data and constants |
| --- | --- |
| GestureEvent | phase (nullable String), localX/localY, stageX/stageY (derived, read-only), modifiers; GESTURE_TWO_FINGER_TAP |
| TransformGestureEvent | scaleX/scaleY, rotation, offsetX/offsetY; GESTURE_PAN, GESTURE_ROTATE, GESTURE_SWIPE, GESTURE_ZOOM |
| PressAndTapGestureEvent | tapLocalX/tapLocalY, tapStageX/tapStageY (derived, read-only); GESTURE_PRESS_AND_TAP |

The scalar fields (except stage positions) are mutable. Default numeric
gesture coordinates, rotation and offsets are zero; scale defaults to one.
The event fields use the same managed storage and shared C++98 core dispatch
as MouseEvent and TouchEvent. Clones retain payload, not the original
target or dispatch flags. updateAfterEvent uses the existing redraw request.
For a script event dispatched through a display target, both local positions
are transformed through that target's world matrix. Both engines use the
same verified event operations, and no separate JIT implementation is needed.

```actionscript
import flash.events.GesturePhase;
import flash.events.TransformGestureEvent;

var event:TransformGestureEvent = new TransformGestureEvent(
    TransformGestureEvent.GESTURE_PAN, true, false,
    GesturePhase.UPDATE, 10, 20, 1, 1, 0, 5, -2);
dispatchEvent(event);
```

This part provides script-created data only. It does not declare physical
gesture support in Multitouch, open a device, synthesize gestures or
alter the existing C recognizer. Native touch delivery remains exposed
through its existing C APIs; host gesture delivery is a separate step.
AIR-only later velocity and directional-tap features are deferred to their
corresponding milestone. The diagnostic toString formatting is readable
rather than an emulation of historical subclass formatting bugs.
Physical devices, 3D stage position parity and platform routing remain open.

Reference: [GestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/GestureEvent.html),
[TransformGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/TransformGestureEvent.html),
[PressAndTapGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/PressAndTapGestureEvent.html).
