# fvm_styxrpc_dis_info

[English](STYX_RPC_DIS_INFO_C.md) · [Декларация](../include/flashvm/styxrpc_module.h#L97) · [Реализация](../src/styxrpc/module_info.c#L262) · [Обзор](STYX_RPC_MODULE_INFO.ru.md)

```c
#include <flashvm/styxrpc_module.h>

FVM_Result fvm_styxrpc_dis_info(FVM_Context *context,
    const void *image, size_t size, FVM_Value *out);
```

Подключите мост `flashvm_styxrpc`, собранный с `FVM_ENABLE_STYXRPC`. Передайте действующий `context` владельца FlashVM, читаемый буфер `image` и его точную длину `size` в байтах, а также доступный для записи `out`. Все указатели обязательны. Байты образа должны оставаться неизменными до возврата. При отсутствии известного завершающего блока функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) и значение undefined. Проверка команд Dis в эту операцию не входит.

При наличии метаданных [`FVM_OK`](../include/flashvm/flashvm.h#L44) даёт локальный Object с `name`, `source` и [symbol](STYX_RPC_INFO_SYMBOL.ru.md). Недопустимые аргументы или повреждённый распознанный блок дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Выделение памяти у владельца и в нативной куче может вернуть [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) или другую ошибку FlashVM. Используйте `out` после успеха и закрепите Object перед следующим выделением памяти. Исходный буфер можно освободить сразу после вызова. Для операции не требуется сессия Styx. Образ не загружается и не исполняется.

```c
FVM_Value info;
FVM_Result status = fvm_styxrpc_dis_info(context, bytes, length, &info);
if (status == FVM_OK && info.type == FVM_VALUE_OBJECT)
{
    /* Сохраните или закрепите info по обычным правилам FlashVM. */
}
```

[Формат образа](../../lib/styxrpc/DIS_INTERFACE.ru.md) · [Чтение открытого файла](STYX_RPC_FILE_MODULEINFO.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_dis_info` | function | [include/flashvm/styxrpc_module.h:120](../include/flashvm/styxrpc_module.h#L120) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `FVM_VALUE_OBJECT` | enum constant | [include/flashvm/value.h:21](../include/flashvm/value.h#L21) |
<!-- source-links:end -->
