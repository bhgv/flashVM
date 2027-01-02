# fvm_native_extension_unpublish

[English](FVM_NATIVE_EXTENSION_UNPUBLISH.md) · [Общий механизм объектов](NATIVE_EXTENSION_OBJECTS.ru.md)

## Назначение

Удалить опубликованное имя, только если его текущее собственное значение ещё ссылается на ожидаемый объект. Без гостевых вызовов, закрытия модуля и отзыва lease.

## Синтаксис

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_extension_unpublish(FVM_Context *context, const char *name,
    size_t length, FVM_Object *expected);
```

Только в потоке владельца, вне сборки мусора/завершения. Без сетевых вызовов и запуска гостевых скриптов. Заголовок C89, линковка с flashvm. Поддерживаемые локальные загрузчики зависят от ОС.

## Аргументы и владение

`context` — живая ВМ владельца. `name` — имя WTF-8 с длиной `length` без терминатора. `expected` — живой объект данного контекста; удержать, если нет другого корня. Сравнение не даёт очистке одного backend удалить его замену.

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) удаляет член, [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) — отсутствует либо заменён, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный владелец/аргументы, [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — отказ выделения для имени. Сохранённые значения живут при наличии корней. Отдельно закрыть или отозвать lease до освобождения состояния.

## Пример

```c
FVM_Result status = fvm_native_module_close(module);
if (status == FVM_OK) {
    status = fvm_native_extension_unpublish(context, "CAD", 3, cad);
}
```

[Полная последовательность для CAD](CAD_MODULE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_extension_unpublish` | function | [include/flashvm/native_module.h:231](../include/flashvm/native_module.h#L231) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../include/flashvm/native_module.h#L252) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
