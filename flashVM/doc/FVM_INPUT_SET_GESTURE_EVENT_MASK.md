# fvm_input_set_gesture_event_mask

[Русский](FVM_INPUT_SET_GESTURE_EVENT_MASK.ru.md) · [Gesture contract](AVM2_GESTURE_EVENTS.md) · [API](API_INDEX.md)

## Purpose

Declare supported recognized event types for this context. This controls Multitouch.supportsGestureEvents and supportedGestures; it is not a hardware operation.

## Synopsis

[flashvm/gesture_event.h](../include/flashvm/gesture_event.h) · [Implementation](../src/capi/mouse_listeners.cpp)

```c
#include "flashvm/gesture_event.h"

FVM_Result fvm_input_set_gesture_event_mask(FVM_Context *context, unsigned long mask);
```

## Parameters

- context — borrowed live VM context; call only on the owning thread.
- mask — zero or a bitwise OR of the six FVM_GESTURE_EVENT_* kinds. Reject all bits outside [FVM_GESTURE_EVENT_MASK_ALL](../include/flashvm/gesture_event.h#L24).

## Result and side effects

[FVM_OK](../include/flashvm/flashvm.h#L44) updates only this context; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) preserves the former mask for invalid input, GC or teardown. No allocation, callback, device detection, or implicit permission change. Explicit gesture delivery does not depend on this mask.

## Example

```c
FVM_Result status = fvm_input_set_gesture_event_mask(context, FVM_GESTURE_EVENT_PAN | FVM_GESTURE_EVENT_ZOOM);
```

Check status before consuming the result. Complete example including VM creation and cleanup: [C90](../examples/embedding/host_gestures/README.md).

## See also

- [fvm_input_dispatch_gesture_event](FVM_INPUT_DISPATCH_GESTURE_EVENT.md)
- [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.md)
- [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_GESTURE_EVENT_MASK_ALL` | macro / define | [include/flashvm/gesture_event.h:24](../include/flashvm/gesture_event.h#L24) |
| `FVM_GESTURE_EVENT_PAN` | enum constant | [include/flashvm/gesture_event.h:16](../include/flashvm/gesture_event.h#L16) |
| `FVM_GESTURE_EVENT_ZOOM` | enum constant | [include/flashvm/gesture_event.h:18](../include/flashvm/gesture_event.h#L18) |
| `fvm_input_dispatch_gesture_event` | function | [include/flashvm/gesture_event.h:62](../include/flashvm/gesture_event.h#L62) |
| `fvm_input_enqueue_gesture_event` | function | [include/flashvm/input_queue.h:63](../include/flashvm/input_queue.h#L63) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
