# fvm_input_dispatch_gesture_event

[English](FVM_INPUT_DISPATCH_GESTURE_EVENT.md) · [Контракт жестов](AVM2_GESTURE_EVENTS.ru.md) · [API](API_INDEX.ru.md)

## Назначение

Синхронно доставить распознанный жест на активную сцену AVM2 FP10.1. Выбор цели и гостевые вызовы выполняются общим нативным диспетчером.

## Сигнатура

[flashvm/gesture_event.h](../include/flashvm/gesture_event.h) · [Реализация](../src/capi/mouse_listeners.cpp)

```c
#include "flashvm/gesture_event.h"

FVM_Result fvm_input_dispatch_gesture_event(FVM_Context *context, const FVM_GestureEventSample *sample);
```

## Параметры

- context — живой контекст VM, вызов только из потока владельца.
- sample — заимствованная инициализированная запись со struct_size равным sizeof(*sample), одним известным видом, допустимой фазой и конечными координатами сцены. Используются поля данного вида. Нормализация pan/zoom/swipe описана в контракте.

## Результат и побочные эффекты

[FVM_OK](../include/flashvm/flashvm.h#L44) — завершённая доставка (включая отсутствие слушателей), [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — нет активной сцены, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — старый профиль или AVM1, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — ошибочный отсчёт, контекст или рекурсивный вход; ошибки выделения/гостя передаются. Запись копируется, указатель не сохраняется. VM не меняет основную мышь и не открывает устройства.

## Пример

```c
FVM_Result status = fvm_input_dispatch_gesture_event(context, &sample);
```

Проверяйте status до использования результата. Полный пример с созданием и уничтожением VM: [C90](../examples/embedding/host_gestures/README.ru.md).

## См. также

- [fvm_input_enqueue_gesture_event](FVM_INPUT_ENQUEUE_GESTURE_EVENT.ru.md)
- [fvm_input_set_gesture_event_mask](FVM_INPUT_SET_GESTURE_EVENT_MASK.ru.md)
- [fvm_input_get_gesture_event_mask](FVM_INPUT_GET_GESTURE_EVENT_MASK.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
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
