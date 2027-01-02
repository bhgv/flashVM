# fvm_native_module_object

[English](FVM_NATIVE_MODULE_OBJECT.md) · [Общий механизм объектов](NATIVE_EXTENSION_OBJECTS.ru.md)

## Назначение

Собрать приватный Object со всеми экспортами открытого доверенного модуля V1/V2. Без глобальных имён, загрузки или вызова гостя.

## Синтаксис

```c
#include "flashvm/native_module.h"
FVM_Result fvm_native_module_object(FVM_NativeModule *module, FVM_Object **out);
```

Только в потоке владельца, вне сборки мусора/завершения. Без сетевых вызовов и запуска гостевых скриптов. Заголовок C89, линковка с flashvm. Поддерживаемые локальные загрузчики зависят от ОС.

## Аргументы и владение

`module` — действующий проверенный handle хоста. `out` — выходная ячейка, не меняется при отказе. Результат заимствован из ВМ владельца; закрепить или поместить в удерживаемый объект до GC. Каждый экспорт — собственный Function с учтённым lease. Повторные вызовы для одного handle разделяют состояние, отдельные открытия независимы.

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) возвращает полный Object; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный, отсоединённый или занятый handle, неверные/повторные имена (текущие правила регистра), числовой индекс либо `__proto__`. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — нехватка памяти; прочие ошибки проверки от декодера ключей. Частичные lease отзываются, прежние регистрации сохраняются. Явно закрыть через [`fvm_native_module_close`](../include/flashvm/native_module.h#L252) (также после отсоединения).

## Пример

```c
FVM_Object *cad = 0;
FVM_Result status = fvm_native_module_object(module, &cad);
if (status == FVM_OK) {
    status = fvm_native_extension_publish(context, "CAD", 3, cad);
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
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../include/flashvm/native_module.h#L252) |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:26](../src/capi/native_module.cpp#L26) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
