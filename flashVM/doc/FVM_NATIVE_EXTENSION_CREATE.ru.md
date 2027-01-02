# fvm_native_extension_create

[English](FVM_NATIVE_EXTENSION_CREATE.md) · [Общий механизм объектов](NATIVE_EXTENSION_OBJECTS.ru.md)

## Назначение

Создать новый обычный Object для AVM1 и AVM2 без локальной DSO. Для встроенных обработчиков или методов удалённого прокси.

## Синтаксис

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_extension_create(FVM_Context *context, FVM_Object **out);
```

Только в потоке владельца, вне сборки мусора/завершения. Без сетевых вызовов и запуска гостевых скриптов. Заголовок C89, линковка с flashvm. Поддерживаемые локальные загрузчики зависят от ОС.

## Аргументы и владение

`context` — живой владелец, `out` — выходная ячейка. Закрепить результат до GC. Функция не выделяет состояние модуля или lease; используйте [`fvm_native_lease_create`](../include/flashvm/native_lease.h#L38) и [`fvm_object_set`](../include/flashvm/value.h#L106) для членов. Хост владеет обработчиками и их независимым состоянием.

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) создаёт Object; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверные аргументы или недоступный владелец; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — нехватка памяти. При ошибке выход не меняется. Нативный код не загружается.

## Пример

```c
FVM_Object *service = 0;
FVM_Result status = fvm_native_extension_create(context, &service);
if (status == FVM_OK) {
    status = fvm_native_extension_publish(context, "Service", 7, service);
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
| `fvm_native_extension_create` | function | [include/flashvm/native_module.h:207](../include/flashvm/native_module.h#L207) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `fvm_object_set` | function | [include/flashvm/value.h:106](../include/flashvm/value.h#L106) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
