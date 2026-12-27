# fvm_input_set_max_touch_points

[English](FVM_INPUT_SET_MAX_TOUCH_POINTS.md) · [Контракт Multitouch](AVM2_MULTITOUCH.ru.md) · [API](API_INDEX.ru.md)

## Назначение

Задать заявленное число касаний. Задаёт декларацию, читаемую Multitouch.maxTouchPoints. Ноль значит, что возможности не заявлены; supportsTouchEvents возвращает false.

## Сигнатура

[flashvm/touch.h](../include/flashvm/touch.h) · [Реализация](../src/capi/mouse_listeners.cpp)

```c
#include "flashvm/touch.h"

FVM_Result fvm_input_set_max_touch_points(FVM_Context *context, unsigned long count);
```

## Параметры

- context — живой контекст VM, заимствованный на время вызова. Вызов только из потока владельца.
- count — заявленное число одновременных контактов, 0..2147483647. Это не размер таблицы контактов и не предел явной доставки.

## Результат и побочные эффекты

[FVM_OK](../include/flashvm/flashvm.h#L44) — успех; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — null, некорректный аргумент или контекст в процессе GC/завершения. При ошибке прежнее состояние сохраняется. Функция не блокируется и не выполняет гостевой код. Владение не передаётся.

При успехе заменяет декларацию; не открывает устройство, не создаёт события и не меняет режим.

C89 ABI доступен независимо от выбранного профиля; AS3 имена допущены только FP10.1/SWF10.

## Пример

```c
FVM_Result status = fvm_input_set_max_touch_points(context, 2);
```

Проверяйте status до использования результата. Полный пример с созданием и уничтожением контекста: [C90](../examples/embedding/touch_input/README.ru.md).

## См. также

- [fvm_input_get_max_touch_points](FVM_INPUT_GET_MAX_TOUCH_POINTS.ru.md)
- [fvm_input_set_multitouch_mode](FVM_INPUT_SET_MULTITOUCH_MODE.ru.md)
- [fvm_input_get_multitouch_mode](FVM_INPUT_GET_MULTITOUCH_MODE.ru.md)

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
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
