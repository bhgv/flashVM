# fvm_input_set_gesture_event_mask

[English](FVM_INPUT_SET_GESTURE_EVENT_MASK.md) · [Контракт жестов](AVM2_GESTURE_EVENTS.ru.md) · [API](API_INDEX.ru.md)

## Назначение

Заявить поддерживаемые виды распознанных событий для контекста. Управляет Multitouch.supportsGestureEvents и supportedGestures; не аппаратная операция.

## Сигнатура

[flashvm/gesture_event.h](../include/flashvm/gesture_event.h) · [Реализация](../src/capi/mouse_listeners.cpp)

```c
#include "flashvm/gesture_event.h"

FVM_Result fvm_input_set_gesture_event_mask(FVM_Context *context, unsigned long mask);
```

## Параметры

- context — живой контекст VM, вызов только из потока владельца.
- mask — ноль или побитовое OR шести видов FVM_GESTURE_EVENT_*. Все биты вне [FVM_GESTURE_EVENT_MASK_ALL](../include/flashvm/gesture_event.h#L24) отвергаются.

## Результат и побочные эффекты

[FVM_OK](../include/flashvm/flashvm.h#L44) меняет только данный контекст; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) сохраняет прежнюю маску при ошибочном вводе, GC или завершении. Нет выделения, callback, опроса устройств или неявного изменения доступа. Явная доставка от маски не зависит.

## Пример

```c
FVM_Result status = fvm_input_set_gesture_event_mask(context, FVM_GESTURE_EVENT_PAN | FVM_GESTURE_EVENT_ZOOM);
```

Проверяйте status до использования результата. Полный пример с созданием и уничтожением VM: [C90](../examples/embedding/host_gestures/README.ru.md).

## См. также

- [fvm_input_dispatch_gesture_event](FVM_INPUT_DISPATCH_GESTURE_EVENT.ru.md)
- [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.ru.md)
- [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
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
