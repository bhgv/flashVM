# styxrpc_ref_names_next

[English](ref_names_next.md) · [Объявление](../include/styxrpc/ref_names.h#L46) · [Метаданные ADT](../REF_NAMES.ru.md)

Читает запись и сдвигает открытый курсор метаданных.

## Синтаксис

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_next(StyxRpcRefNames *cursor, StyxRpcRefNamesEntry *entry);
```

`StyxRpc::rpc`

## Параметры и результат

`cursor` получен при открытии файла. В `entry` записываются имя, сигнатура, список позиций и полный диапазон записи. Результат 1 означает прочитанную запись, 0 — конец файла, -1 — повреждённую запись. Конец файла и отказ сохраняют курсор и выход. Все диапазоны заимствуют байты файла.

Операция работает с локальными байтами без выделений памяти и сетевого ожидания. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
