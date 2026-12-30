# fvm_input_dispatch_gesture_event

[Русский](FVM_INPUT_DISPATCH_GESTURE_EVENT.ru.md) · [Gesture contract](AVM2_GESTURE_EVENTS.md) · [API](API_INDEX.md)

## Purpose

Synchronously deliver one recognized gesture to the live FP10.1 AVM2 scene. Hit testing and the guest callbacks execute using the shared native event dispatcher.

## Synopsis

[flashvm/gesture_event.h](../include/flashvm/gesture_event.h) · [Implementation](../src/capi/mouse_listeners.cpp)

```c
#include "flashvm/gesture_event.h"

FVM_Result fvm_input_dispatch_gesture_event(FVM_Context *context, const FVM_GestureEventSample *sample);
```

## Parameters

- context — borrowed live VM context; call only on the owning thread.
- sample — borrowed initialized record with struct_size equal to sizeof(*sample), one known kind, valid phase and finite stage coordinates. Only kind-specific fields are used. See the gesture contract for pan/zoom/swipe normalization.

## Result and side effects

[FVM_OK](../include/flashvm/flashvm.h#L44) for completed delivery (including no listeners), [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for no active scene, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for an older or AVM1 movie, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad sample, bad context or recursive delivery; allocation/guest errors propagate. The record is copied; no pointer is retained. The VM does not change primary mouse state or establish device access.

## Example

```c
FVM_Result status = fvm_input_dispatch_gesture_event(context, &sample);
```

Check status before consuming the result. Complete example including VM creation and cleanup: [C90](../examples/embedding/host_gestures/README.md).

## See also

- [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.md)
- [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.md)
- [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_GestureEventSample` | struct | [include/flashvm/gesture_event.h:37](../include/flashvm/gesture_event.h#L37) |
| `fvm_input_dispatch_gesture_event` | function | [include/flashvm/gesture_event.h:62](../include/flashvm/gesture_event.h#L62) |
| `fvm_input_enqueue_gesture_event` | function | [include/flashvm/input_queue.h:63](../include/flashvm/input_queue.h#L63) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
