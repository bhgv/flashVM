# styxrpc_exchange_recv

[English](exchange_recv.md) · [Заголовок](../include/styxrpc/exchange.h) · [Реализация](../src/exchange.c) · [Руководство](exchange.ru.md)

```c
#include <styxrpc/exchange.h>
StyxRpcStatus styxrpc_exchange_recv(StyxRpcExchange *exchange, StyxRpcExchangeView view,
    StyxRpcExchangeKind *kind, void *bytes, size_t capacity, size_t *size);
```

Вызывайте в потоке владельца, чтобы извлечь старейшее сообщение в буфер
размером `capacity` байт. `STYXRPC_EXCHANGE_TYPED` выдаёт известные
скаляры в типизированном представлении SDK. `STYXRPC_EXCHANGE_WIRE`
возвращает полную запись и устанавливает `kind` в `STYXRPC_EXCHANGE_RECORD`.
Для прежнего скалярного сообщения очередь строит каноническую S-запись.

`STYXRPC_OK` записывает тип и длину и снимает одну запись.
`STYXRPC_MORE` означает пустую очередь. При неверном представлении,
указателях или недостаточной ёмкости `STYXRPC_INVALID` сохраняет
очередь и выходы. Копия принадлежит вызывающему. Запросов Styx нет.
