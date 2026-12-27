# Player 10.1 TouchEvent and explicit host contacts (R09)

[Русский](AVM2_TOUCH_EVENT.ru.md) · [API profiles](AVM2_API_PROFILE.md) ·
[AS3 tutorial](../examples/actionscript/swf10_touch/README.md) ·
[C90 host tutorial](../examples/embedding/touch_input/README.md)

## Native class

The first 10.1-only class admitted by the new name gate is
flash.events.TouchEvent. Select [FVM_AVM2_API_FP10_1](../include/flashvm/avm2_api_profile.h#L19) before loading SWF 10.
AUTO, FP10.0, FP9 and SWF 9 cannot resolve this class, whether by static
ABC names or reflection. The constructor exposes the type, bubbles,
cancelable flags, signed ID, primary flag, local coordinates, size,
pressure, related object and modifier values. The shared input-event
table handles setters, clone, toString and typed access; ordinary Event
dispatch supplies bubbling and cancellation. The related-object
inaccessibility flag is only event data, not a new access check.

The eight TOUCH_* event constants are available. updateAfterEvent uses
the existing Stage redraw scheduling. Script-generated events use the
same local/stage conversion path as MouseEvent; host samples preserve
the exact stage coordinate snapshot and inverse hit-test coordinates.

## Portable C90 host contract

Include [flashvm/touch.h](../include/flashvm/touch.h). The synchronous call
`fvm_input_dispatch_touch(context, phase, &sample)` uses the existing
input dispatch guard, scene hit testing, rooted ancestor path and work
budget. The data are copied before dispatch; no device is opened.

| Field | Meaning |
| --- | --- |
| struct_size | Set to sizeof([FVM_TouchSample](../include/flashvm/touch.h#L26)) |
| point_id | Signed AS3 int contact identity |
| primary | 0 or 1, provided by the host |
| stage_x, stage_y | Finite stage pixels |
| size_x, size_y | Nonnegative sensor extents or NaN |
| pressure | In [0,1] or NaN |

```c
FVM_TouchSample contact;
contact.struct_size = (unsigned long)sizeof(contact);
contact.point_id = 11;
contact.primary = 1;
contact.stage_x = 30;
contact.stage_y = 40;
contact.size_x = 4;
contact.size_y = 6;
contact.pressure = 0.5;
status = fvm_input_dispatch_touch(context, FVM_TOUCH_EVENT_BEGIN, &contact);
```

The host supplies [FVM_TOUCH_EVENT_BEGIN](../include/flashvm/touch.h#L14)/MOVE/END/TAP. In early 0.2635
the BEGIN/MOVE/END names collided with [FVM_TouchAction](../include/flashvm/gesture_recognizer.h#L17); the new names are
distinct and the numeric values are unchanged. Every sample is hit-tested
independently. Multiple IDs can be interleaved without altering the
primary mouse position, press, drag or focus. Missing Stage returns
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49); an incompatible active movie returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48);
invalid data or recursive input returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) before
guest execution. Listener or work-budget failures are propagated.

## Deferred delivery

Include [flashvm/input_queue.h](../include/flashvm/input_queue.h).
`fvm_input_enqueue_touch(context, phase, &sample)` copies a validated
sample into the common gesture, mouse and keyboard FIFO. Capture does not
execute script; [`fvm_input_pump`](../include/flashvm/input_queue.h#L69) checks Stage and profile, resolves the target
and invokes the same synchronous dispatcher. A failure consumes only the
current entry; callback additions are not part of the current entry batch.
See [FIFO contract](INPUT_QUEUE.md).
The capacity remains 1024 shared entries on the VM-owning thread.

## Explicitly not yet implemented

This is an individual contact delivery contract. It does not own device
lifecycle, infer tap or hover transitions, synthesize primary mouse
events, automatically select device routing from [Multitouch.inputMode](AVM2_MULTITOUCH.md),
dispatch host gesture events or open a hardware device. See the
[script-created gesture classes](AVM2_GESTURE_EVENTS.md). AIR command/control modifier
fields are accepted as event values; system modifier detection is not
claimed. Historical exact string ordering, script-generated 3D stage
coordinate parity and mixed-version Stage behavior remain open.
The native input adapter for SDL/Android/other ports must be tested
on actual hardware separately.

Reference: [Flash Platform API TouchEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/TouchEvent.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP10_1` | enum constant | [include/flashvm/avm2_api_profile.h:19](../include/flashvm/avm2_api_profile.h#L19) |
| `fvm_input_dispatch_touch` | function | [include/flashvm/touch.h:48](../include/flashvm/touch.h#L48) |
| `fvm_input_enqueue_touch` | function | [include/flashvm/input_queue.h:55](../include/flashvm/input_queue.h#L55) |
| `fvm_input_pump` | function | [include/flashvm/input_queue.h:69](../include/flashvm/input_queue.h#L69) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_TOUCH_EVENT_BEGIN` | enum constant | [include/flashvm/touch.h:14](../include/flashvm/touch.h#L14) |
| `FVM_TouchAction` | enum | [include/flashvm/gesture_recognizer.h:17](../include/flashvm/gesture_recognizer.h#L17) |
| `FVM_TouchSample` | struct | [include/flashvm/touch.h:26](../include/flashvm/touch.h#L26) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
