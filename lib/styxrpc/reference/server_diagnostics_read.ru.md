# server_diagnostics_read

[English](server_diagnostics_read.md) · [StyxRPC](../DIAGNOSTICS.ru.md)

```c
#include <styxrpc/diagnostics.h>
int styxrpc_server_diagnostics_read(StyxRpcServer *server, StyxRpcServerDiagnostics *out);
```

Заполняет принадлежащую вызывающему структуру `out` текущим состоянием
очереди ответов и накопленными замерами сервера. Вызывайте у владельца
между тактами или из его колбэка. Возвращает единицу при успехе или ноль без
изменения `out` при NULL или отключённом профилировании. Снимок включает
завершённые интервалы и не ждёт транспорта или отложенных исполнителей.
Длительности выражаются в наносекундах.

`StyxRpc::serve`

[server_diagnostics_enable](server_diagnostics_enable.ru.md) · [Header](../include/styxrpc/diagnostics.h#L91) · [Source](../src/serve_diagnostics.inc#L38) · [Test](../tests/flashvm/named_buffer_sdk.c)
