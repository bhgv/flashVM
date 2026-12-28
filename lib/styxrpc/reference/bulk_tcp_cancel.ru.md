# `styxrpc_bulk_tcp_cancel`

[English](bulk_tcp_cancel.md) · [Исходник](../src/bulk_tcp.c)

```c
#include <styxrpc/bulk_tcp.h>

void styxrpc_bulk_tcp_cancel(StyxRpcBulkTcp *end);
```

C SDK для Linux. Подключите `StyxRpc::bulk_tcp`.

Запрашивает отмену `end` и пробуждает работника, ожидающего сокет. Вызов допустим из любого потока, пока конец принадлежит приложению. Допустимы `NULL` и повторные вызовы. Работник завершает текущий колбэк приложения самостоятельно. Отмена применяется к активным и ожидающим обменам. Из владельца порта [обслужите обмен](bulk_tcp_step.ru.md), чтобы поставить ABORT в очередь для уже начатой передачи.

[Настройка TCP](../BULK_TCP.ru.md) · [Пример с двумя процессами](../tests/bulk_tcp.c)
