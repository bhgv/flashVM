# fvm_native_extension_publish

[English](FVM_NATIVE_EXTENSION_PUBLISH.md) · [Общий механизм объектов](NATIVE_EXTENSION_OBJECTS.ru.md)

## Назначение

Опубликовать обычный Object как именованное расширение в `Extensions` (AVM1) и `flashvm.Extensions` (AVM2). Создать пространство при отсутствии.

## Синтаксис

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_extension_publish(FVM_Context *context, const char *name,
    size_t length, FVM_Object *object);
```

Только в потоке владельца, вне сборки мусора/завершения. Без сетевых вызовов и запуска гостевых скриптов. Заголовок C89, линковка с flashvm. Поддерживаемые локальные загрузчики зависят от ОС.

## Аргументы и владение

`context` — живой владелец. `name` — байты WTF-8 с длиной `length` без терминатора. `object` — обычный Object того же владельца, например от [`fvm_native_module_object`](../include/flashvm/native_module.h#L196) или [`fvm_native_extension_create`](../include/flashvm/native_module.h#L207). Числовые индексы и встроенное имя прототипа не допускаются. Гостевой getter/setter не вызывается. Публикация удерживает объект пространством, не владеет handle. Явная замена меняет значение члена, не сохранённые Function или их lease.

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует запись. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверные аргументы, чужой владелец/тип, зарезервированные имена либо несовместимое существующее пространство. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — нехватка памяти; отказ сохраняет прежние записи. Пространство видно гостю владельца и не является границей авторизации.

## Пример

```c
FVM_Result status = fvm_native_extension_publish(context, "CAD", 3, cad);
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
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
