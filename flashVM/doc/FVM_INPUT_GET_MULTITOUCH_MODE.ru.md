# fvm_input_get_multitouch_mode

[English](FVM_INPUT_GET_MULTITOUCH_MODE.md) · [Контракт Multitouch](AVM2_MULTITOUCH.ru.md) · [API](API_INDEX.ru.md)

## Назначение

Прочитать запрос режима касаний. Читает общий запрос inputMode, включая изменения из AS3, независимо от других контекстов.

## Сигнатура

[flashvm/touch.h](../include/flashvm/touch.h) · [Реализация](../src/capi/mouse_listeners.cpp)

```c
#include "flashvm/touch.h"

FVM_Result fvm_input_get_multitouch_mode(FVM_Context *context, FVM_MultitouchMode *mode);
```

## Параметры

- context — живой контекст VM, заимствованный на время вызова. Вызов только из потока владельца.
- mode — ненулевой доступный для записи [FVM_MultitouchMode](../include/flashvm/touch.h#L55). При успехе получает NONE, GESTURE или TOUCH_POINT; при ошибке не меняется.

## Результат и побочные эффекты

[FVM_OK](../include/flashvm/flashvm.h#L44) — успех; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — null, некорректный аргумент или контекст в процессе GC/завершения. При ошибке прежнее состояние сохраняется. Функция не блокируется и не выполняет гостевой код. Владение не передаётся.

Без опроса устройства, выделения памяти или сохранения указателя результата.

C89 ABI доступен независимо от выбранного профиля; AS3 имена допущены только FP10.1/SWF10.

## Пример

```c
FVM_MultitouchMode mode;
FVM_Result status = fvm_input_get_multitouch_mode(context, &mode);
```

Проверяйте status до использования результата. Полный пример с созданием и уничтожением контекста: [C90](../examples/embedding/touch_input/README.ru.md).

## См. также

- [fvm_input_set_max_touch_points](FVM_INPUT_SET_MAX_TOUCH_POINTS.ru.md)
- [fvm_input_get_max_touch_points](FVM_INPUT_GET_MAX_TOUCH_POINTS.ru.md)
- [fvm_input_set_multitouch_mode](FVM_INPUT_SET_MULTITOUCH_MODE.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
| `fvm_input_get_max_touch_points` | function | [include/flashvm/touch.h:69](../include/flashvm/touch.h#L69) |
| `fvm_input_get_multitouch_mode` | function | [include/flashvm/touch.h:78](../include/flashvm/touch.h#L78) |
| `fvm_input_set_max_touch_points` | function | [include/flashvm/touch.h:68](../include/flashvm/touch.h#L68) |
| `fvm_input_set_multitouch_mode` | function | [include/flashvm/touch.h:77](../include/flashvm/touch.h#L77) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MultitouchMode` | enum | [include/flashvm/touch.h:55](../include/flashvm/touch.h#L55) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
