# `styxrpc_bulk_tcp_control_recv`

[English](bulk_tcp_control_recv.md) · [Исходник](../src/bulk_tcp.c)

```c
#include <styxrpc/bulk_tcp.h>

int styxrpc_bulk_tcp_control_recv(struct StyxRpcMessagePort *port, void *context,
    const void *payload, size_t size);
```

C SDK для Linux. Подключите `StyxRpc::bulk_tcp`.

Применяет одну запись заимствованного порта `port`. Зарегистрируйте функцию для `STYXRPC_BULK_TCP_TYPE` версии `STYXRPC_BULK_TCP_VERSION` или направьте к ней запись по ID из потока владельца порта. `context` указывает на разрешённый `StyxRpcBulkTcp`. `payload` содержит `size` байтов, заимствованных на время вызова. Размер записи профиля равен `STYXRPC_BULK_CONTROL_BYTES`.

Возвращает единицу для допустимых записей, включая запоздалые записи завершённой отмены той же передачи, или ноль при ошибке аргумента, записи либо перехода состояния. Допустимая запись может поставить ответ в очередь и запустить работника. Снимите регистрацию перед освобождением конца.

[Настройка TCP](../BULK_TCP.ru.md) · [Пример с двумя процессами](../tests/bulk_tcp.c)
