# styxrpc_carrier_drop

[English](carrier_drop.md) · [Заголовок](../include/styxrpc/named_srecord.h) · [Реализация](../src/named_channel_client.c) · [Именованная служба](named_channel.ru.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_carrier_drop(struct StyxClient *session,
    const unsigned char token[STYXRPC_CARRIER_TICKET]);
```

Сбрасывает неиспользованный 24-байтовый жетон через сессию реестра-владельца. Реестр освобождает кадр и удерживаемые ссылки. Буфер жетона остаётся у вызывающего. Вызов может ожидать Styx I/O. `STYXRPC_IO_OK` означает, что жетон погашен или уже отсутствовал. Остальные результаты сообщают об ошибке сессии или транспорта.
