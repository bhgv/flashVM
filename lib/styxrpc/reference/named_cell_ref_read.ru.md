# styxrpc_named_cell_ref_read

[English](named_cell_ref_read.md) · [Объявление](../include/styxrpc/named_cell.h#L62) · [Реализация](../src/named_cell_wire.c#L240)

Допускает корневой дескриптор и дескриптор пути. Замыкающий байт
должен совпадать с концом последнего ключа.

Типизированный кодек сохраняет различие числовых и строковых ключей. [`styxrpc_named_cell_path_read`](named_cell_path_read.ru.md)

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_ref_read(const void *frame, size_t size,
    StyxRpcNamedField *keys, size_t capacity, size_t *count);
```

| Аргумент | Назначение |
| --- | --- |
| `frame` | Заимствованный кадр тега 8. Жетон расположен в байтах 1–24. |
| `size` | Размер кадра в байтах, включая тег, до 65 536. |
| `keys` | Выход для срезов заимствованных ключей. NULL включает проверку без срезов. |
| `capacity` | Число доступных элементов keys. При NULL не используется. |
| `count` | Обязательный выход. Ноль у корневого кадра, 1–32 у пути. |

Возвращает 1 при успехе, 0 при неправильном параметре, размере или
раскладке. При отказе `keys` и `count` сохраняются. Срезы действуют, пока
действует буфер `frame`. Функция проверяет только границы. Доступность
жетона и смысл байтов ключа проверяются отдельно.

```c
size_t depth;
if (styxrpc_named_cell_ref_read(frame, length, NULL, 0, &depth))
{
    const unsigned char *token = (const unsigned char *)frame + 1;
    /* Подключение ячейки использует только token. depth — число ключей. */
}
```

Доступна в переносимом `StyxRpc::rpc`. Без I/O и выделения памяти. Вызовы с отдельными выходными буферами могут выполняться параллельно.

[Протокол](named_cell.ru.md) · [Исполняемая проверка](../tests/named_cell.c)
