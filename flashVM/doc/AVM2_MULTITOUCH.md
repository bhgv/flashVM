# Player 10.1 Multitouch and host input capabilities (R09)

[Русский](AVM2_MULTITOUCH.ru.md) · [API profiles](AVM2_API_PROFILE.md) ·
[TouchEvent](AVM2_TOUCH_EVENT.md) · [FIFO](INPUT_QUEUE.md) ·
[AS3 tutorial](../examples/actionscript/swf10_multitouch/README.md) ·
[C90 tutorial](../examples/embedding/touch_input/README.md)

## ActionScript interface

Select FP10.1 before loading SWF 10. Both native classes are static-only:
`flash.ui.Multitouch` and `flash.ui.MultitouchInputMode`. Earlier profiles
and SWF 9 exclude them (including reflection).

| Property | Meaning |
| --- | --- |
| maxTouchPoints | Maximum simultaneous contacts declared by the host; initially 0 |
| supportsTouchEvents | True when the declared count is positive |
| supportsGestureEvents | True when the declared gesture mask is nonzero |
| supportedGestures | Fresh fixed Vector.<String> of declared event names, or null for mask zero |
| inputMode | Read/write string: gesture (default), touchPoint or none |

The mode constants GESTURE, TOUCH_POINT and NONE belong to
MultitouchInputMode. Invalid mode strings give ArgumentError #2008 and
preserve the previous value. The capabilities are read-only.

```actionscript
import flash.ui.Multitouch;
import flash.ui.MultitouchInputMode;

if (Multitouch.supportsTouchEvents)
{
    Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;
}
```

## Portable host contract

Include [flashvm/touch.h](../include/flashvm/touch.h).

| C API | Arguments and result |
| --- | --- |
| [fvm_input_set_max_touch_points](FVM_INPUT_SET_MAX_TOUCH_POINTS.md) | context, unsigned long count (0..2147483647) |
| [fvm_input_get_max_touch_points](FVM_INPUT_GET_MAX_TOUCH_POINTS.md) | context, unsigned long *count |
| [fvm_input_set_multitouch_mode](FVM_INPUT_SET_MULTITOUCH_MODE.md) | context, [FVM_MultitouchMode](../include/flashvm/touch.h#L55) |
| [fvm_input_get_multitouch_mode](FVM_INPUT_GET_MULTITOUCH_MODE.md) | context, [FVM_MultitouchMode](../include/flashvm/touch.h#L55) *mode |

All four return [FVM_Result](../include/flashvm/flashvm.h#L42) and operate on the VM-owning thread.
Invalid context, output pointer, count or mode returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47);
failed writes do not replace the previous value. Each context starts with
count 0, gesture mask 0 and GESTURE, independent of other contexts. A worker does not
fabricate hardware capabilities. C and AS3 read and write the same mode,
including calls from real JIT.

```c
FVM_MultitouchMode requested;
FVM_Result status;

status = fvm_input_set_max_touch_points(context, 2);
if (status == FVM_OK)
{
    status = fvm_input_get_multitouch_mode(context, &requested);
}
/* Route subsequent OS input according to requested in the host adapter. */
```

Use [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.md) and [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.md) to declare the six supported gesture kinds independently of touch count. The returned vector is a detached snapshot in a fixed order (pan, rotate, zoom, swipe, two-finger tap, press-and-tap). See [Gesture events](AVM2_GESTURE_EVENTS.md) and [host example](../examples/actionscript/swf10_host_gestures/README.md).

The count is a declaration rather than a sensor query or a contact-table
limit. Explicit [`fvm_input_dispatch_touch`](../include/flashvm/touch.h#L48) and [`fvm_input_enqueue_touch`](../include/flashvm/input_queue.h#L56)
are low-level event injection and are intentionally independent of the
requested mode and declared count. An embedding backend uses the request
to choose how to translate device events; no automatic device routing,
gesture synthesis, mouse synthesis or physical device detection is claimed.
No access rules or file/network policies are changed.

The source-only ASC tests exercise static and dynamic names, two live
contexts with different declarations, invalid mode and capability writes,
GC, SWF 9 exclusion, interpreter and native JIT.

Reference: [Flash Platform Multitouch](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/Multitouch.html)
and [MultitouchInputMode](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/ui/MultitouchInputMode.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_dispatch_touch` | function | [include/flashvm/touch.h:48](../include/flashvm/touch.h#L48) |
| `fvm_input_enqueue_touch` | function | [include/flashvm/input_queue.h:56](../include/flashvm/input_queue.h#L56) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_get_max_touch_points` | function | [include/flashvm/touch.h:69](../include/flashvm/touch.h#L69) |
| `fvm_input_get_multitouch_mode` | function | [include/flashvm/touch.h:78](../include/flashvm/touch.h#L78) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
| `fvm_input_set_max_touch_points` | function | [include/flashvm/touch.h:68](../include/flashvm/touch.h#L68) |
| `fvm_input_set_multitouch_mode` | function | [include/flashvm/touch.h:77](../include/flashvm/touch.h#L77) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MultitouchMode` | enum | [include/flashvm/touch.h:55](../include/flashvm/touch.h#L55) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
