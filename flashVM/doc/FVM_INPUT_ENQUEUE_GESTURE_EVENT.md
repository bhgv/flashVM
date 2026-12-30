# fvm_input_enqueue_gesture_event

[Русский](FVM_INPUT_ENQUEUE_GESTURE_EVENT.ru.md) · [Gesture contract](AVM2_GESTURE_EVENTS.md) · [API](API_INDEX.md)

## Purpose

Copy a recognized event into the existing bounded FIFO for later owner-thread dispatch.

## Synopsis

[flashvm/input_queue.h](../include/flashvm/input_queue.h) · [Implementation](../src/capi/input_queue_c.cpp)

```c
#include "flashvm/input_queue.h"

FVM_Result fvm_input_enqueue_gesture_event(FVM_Context *context, const FVM_GestureEventSample *sample);
```

## Parameters

- context — borrowed live VM context; call only on the owning thread.
- sample — borrowed initialized record, same validation as the synchronous API.

## Result and side effects

[FVM_OK](../include/flashvm/flashvm.h#L44) on append; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid sample/context, [FVM_ERROR](../include/flashvm/flashvm.h#L45) on full queue, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) on allocation failure. On error the previous queue is unchanged. No guest execution before pump; stage admission and event callbacks occur only there. No retained pointer.

## Example

```c
FVM_Result status = fvm_input_enqueue_gesture_event(context, &sample);
```

Check status before consuming the result. Complete example including VM creation and cleanup: [C90](../examples/embedding/host_gestures/README.md).

## See also

- [fvm_input_dispatch_gesture_event](FVM_INPUT_DISPATCH_GESTURE_EVENT.md)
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
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GestureEventSample` | struct | [include/flashvm/gesture_event.h:37](../include/flashvm/gesture_event.h#L37) |
| `fvm_input_dispatch_gesture_event` | function | [include/flashvm/gesture_event.h:62](../include/flashvm/gesture_event.h#L62) |
| `fvm_input_enqueue_gesture_event` | function | [include/flashvm/input_queue.h:63](../include/flashvm/input_queue.h#L63) |
| `fvm_input_get_gesture_event_mask` | function | [include/flashvm/gesture_event.h:71](../include/flashvm/gesture_event.h#L71) |
| `fvm_input_set_gesture_event_mask` | function | [include/flashvm/gesture_event.h:70](../include/flashvm/gesture_event.h#L70) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
