# Player 10.1 gesture events (R09)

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
| GestureEvent | phase (nullable String), localX/localY, stageX/stageY (snapshot or derived, read-only), modifiers; GESTURE_TWO_FINGER_TAP |
| TransformGestureEvent | scaleX/scaleY, rotation, offsetX/offsetY; GESTURE_PAN, GESTURE_ROTATE, GESTURE_SWIPE, GESTURE_ZOOM |
| PressAndTapGestureEvent | tapLocalX/tapLocalY, tapStageX/tapStageY (snapshot or derived, read-only); GESTURE_PRESS_AND_TAP |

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

## Host delivery

The portable C89 [gesture_event.h](../include/flashvm/gesture_event.h) interface injects already-recognized events. No device is opened or detected; the host supplies the kind, phase and stage anchor. The VM projects the anchor (and the second press-and-tap point) into the selected target, snapshots the original stage positions and uses the existing rooted ancestor path. Writing local or tap-local coordinates clears the corresponding snapshot. Clones do not retain the dispatch snapshot.

- [fvm_input_dispatch_gesture_event](FVM_INPUT_DISPATCH_GESTURE_EVENT.md) sends synchronously.
- [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.md) copies the record into the same bounded FIFO as touch/key/mouse/legacy gestures.
- [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.md) and [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.md) declare and query supported input independently per context.

The input phase is host-controlled. Swipe and two-finger tap require ALL; swipe offsets are normalized directions -1/0/1 (not a distance). Pan offsets are backend-supplied AS3 translations, zoom provides scale factors and rotate provides degrees. Unused transform fields keep neutral defaults. This is a low-level injection API independent of Multitouch.inputMode and the declared mask; the backend chooses automatic routing. Neither explicit delivery nor a declaration emits mouse events.

The [host gesture example](../examples/actionscript/swf10_host_gestures/README.md) verifies native delivery including transformed coordinates, stable snapshots, copied FIFO, independent capability vectors and native JIT. Physical recognition and platform routing are separate later work; the original C mouse recognizer is unchanged.
AIR-only later velocity and directional-tap features are deferred to their
corresponding milestone. The diagnostic toString formatting is readable
rather than an emulation of historical subclass formatting bugs.
Physical devices, 3D stage position parity and platform routing remain open.

Reference: [GestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/GestureEvent.html),
[TransformGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/TransformGestureEvent.html),
[PressAndTapGestureEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/PressAndTapGestureEvent.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_dispatch_gesture_event` | function | [include/flashvm/gesture_event.h:62](../include/flashvm/gesture_event.h#L62) |
| `fvm_input_enqueue_gesture_event` | function | [include/flashvm/input_queue.h:63](../include/flashvm/input_queue.h#L63) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
<!-- source-links:end -->
