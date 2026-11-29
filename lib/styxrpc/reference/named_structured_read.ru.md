# styxrpc_named_structured_read

[English](named_structured_read.md)

[Формат](named_channel.ru.md#граф-с-живыми-слотами) · [Объявление](../include/styxrpc/named_cell.h#L46) · [Реализация](../src/named_structured_wire.c#L86)

Цель линковки `StyxRpc::rpc`.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_structured_read(const void *frame, size_t size, StyxRpcNamedField *snapshot,
    StyxRpcNamedAttachment *attachments, size_t capacity, size_t *count);
```


Разобрать целый `frame` из `size` байт с тегом 11. Передайте ненулевые
выходы `snapshot`, `attachments` и `count`. В массиве предусмотрено
`capacity` записей. При успехе функция возвращает 1 и заполняет все
выходы. Усечение, превышение размера или ёмкости и неверный снимок
или путь дают 0 с сохранением выходов. Все выданные диапазоны
заимствуют исходный кадр. Функция проверяет сетевую структуру.
Получатель проверяет применимость путей к декодированному графу и
подключает слоты. Вызов не выполняет ввод-вывод и не удерживает ячейки.

```c
StyxRpcNamedField graph;
StyxRpcNamedAttachment items[STYXRPC_NAMED_ATTACHMENTS];
size_t count;
int valid = styxrpc_named_structured_read(frame, size, &graph,
    items, STYXRPC_NAMED_ATTACHMENTS, &count);
```

Присоедините нужные ячейки отдельными арендами до следующей операции
читающего fid, которая может освободить удержание передачи.
[Тест реестра](../tests/named_cell.c).
