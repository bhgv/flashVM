# server_diagnostics_enable

[English](server_diagnostics_enable.md) · [StyxRPC](../DIAGNOSTICS.ru.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_server_diagnostics_enable(StyxRpcServer *server);
```

Включает профилирование транспорта заимствованного хостового сервера
у его владельца. Вызывайте до первого такта диспетчеризации. Возвращает
единицу при успехе и ноль при NULL или после начала диспетчеризации.
Вызов не выполняет сетевых операций, не изменяет сетевой протокол и
не передаёт владение. Настройка действует до освобождения сервера.

`StyxRpc::serve`

[server_diagnostics_read](server_diagnostics_read.ru.md) · [Header](../include/styxrpc/diagnostics.h#L84) · [Source](../src/serve_diagnostics.inc#L26) · [Test](../tests/flashvm/named_buffer_sdk.c)
