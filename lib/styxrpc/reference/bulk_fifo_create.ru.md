# `styxrpc_bulk_fifo_create`

[English](bulk_fifo_create.md)

```c
#include <styxrpc/bulk_fifo.h>

int styxrpc_bulk_fifo_create(uint64_t id, uint64_t length,
    StyxRpcBulkFifo **sender, StyxRpcBulkFifo **receiver);
```

SDK для Linux, цель линковки `StyxRpc::launch`.

Разрешает один локальный поток. Оба владельца находятся в одном процессе. Передайте ненулевой `id`, уникальный в их управляющей сессии, и точное число байтов `length`, включая ноль. Выходные указатели должны различаться. При успехе функция возвращает 1 и два собственных конца. Ноль оставляет выходы прежними. Пара сокетов создаётся при приёме предложения.

[Работа с локальным FIFO](../BULK_FIFO.ru.md)
