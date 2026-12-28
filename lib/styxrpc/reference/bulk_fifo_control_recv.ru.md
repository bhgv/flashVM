# `styxrpc_bulk_fifo_control_recv`

[English](bulk_fifo_control_recv.md)

```c
#include <styxrpc/bulk_fifo.h>

int styxrpc_bulk_fifo_control_recv(struct StyxRpcMessagePort *port,
    void *context, const void *payload, size_t size);
```

SDK для Linux, цель линковки `StyxRpc::launch`.

Зарегистрируйте обработчиком bulk control v1 либо вызовите из диспетчера после поиска ID передачи. `context` содержит заимствованный местный конец. Буфер `payload` длиной `size` байтов заимствуется на время вызова. Передавайте тот же порт в потоке его владельца. Результат 1 означает принятую запись, 0 означает неверный формат, ID, порт или порядок. Штатная отмена завершает свой обмен и сохраняет работу других обменов порта.

[Работа с локальным FIFO](../BULK_FIFO.ru.md)
