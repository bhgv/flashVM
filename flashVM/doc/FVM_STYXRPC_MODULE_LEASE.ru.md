# fvm_styxrpc_module_lease

[English](FVM_STYXRPC_MODULE_LEASE.md) · [Передача функций локальных модулей и DisVM без глобальных имён](AIR_RUNTIME.ru.md#native-private)

```c
#include "flashvm/styxrpc_module.h"
#include "flashvm/function.h"

FVM_Result fvm_styxrpc_module_lease(FVM_Context *context, FVM_Object *proxy,
    const char *name, FVM_Object **function, FVM_NativeLease *out);
```

Подключите flashvm_styxrpc (FVM_ENABLE_STYXRPC=ON). Вызывайте только в потоке владельца вне сборки мусора и уничтожения контекста. Флагов и значений по умолчанию нет.

Привязывает экспорт живого прокси из [fvm_styxrpc_module_load](../include/flashvm/styxrpc_module.h#L79) или того же
типизированного загрузчика. Передайте его контекст, прокси и непустое имя name
с нулём в конце. Имя сравнивается точно с учётом регистра по проверенному описанию,
даже после замены свойства. Запрос интерфейса и сетевой вызов здесь не нужны.
В отдельные ячейки function и out поступят функция и местный номер для отзыва.
Каждая привязка удерживает исходный прокси и каталог. Закрепите функцию до GC.
Сохраните заимствованную сессию и диспетчер обратных вызовов до завершения всех
операций.

[FVM_OK](../include/flashvm/flashvm.h#L44) заполняет оба выхода. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает необъявленное имя.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает чужой, закрытый или неверный прокси, неверное имя,
недоступного владельца или отсутствие выхода. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает нехватку
памяти или номеров. При ошибке оба выхода сохраняются. Вызов идёт через штатный
типизированный адаптер и может ждать до заданного срока. Ошибки преобразования
и удалённого выполнения передаются без автоматического повтора. Отзовите номер
через [fvm_native_lease_revoke](../include/flashvm/native_lease.h#L48) или выгрузите прокси целиком. Отозванная функция
возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) локально.

[Одна кнопка AS3 со сменными обработчиками C и DisVM](../examples/embedding/lease_button/README.ru.md).

## Пример

Используйте закреплённый прокси limbo.dis из сквозного примера в ctx. Немедленный вызов вернёт 42 в value. После отзыва номера прокси остаётся доступен.

```c
FVM_Object *fn;
FVM_NativeLease id;
FVM_Value arg, value;
FVM_Result status = fvm_styxrpc_module_lease(ctx, proxy, "next", &fn, &id);
if (status != FVM_OK)
{
    return status;
}
fvm_value_number(&arg, 41);
status = fvm_function_invoke(ctx, fn, NULL, 1, &arg, &value);
if (fvm_native_lease_revoke(ctx, id) != FVM_OK)
{
    return FVM_ERROR;
}
return status;
```

[Реализация](../src/styxrpc/module_import.c) · [Запускаемый тест](../tests/styxrpc/module-lease.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:48](../include/flashvm/native_lease.h#L48) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_module_lease` | function | [include/flashvm/styxrpc_module.h:90](../include/flashvm/styxrpc_module.h#L90) |
| `fvm_styxrpc_module_load` | function | [include/flashvm/styxrpc_module.h:79](../include/flashvm/styxrpc_module.h#L79) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../include/flashvm/value.h#L50) |
<!-- source-links:end -->
