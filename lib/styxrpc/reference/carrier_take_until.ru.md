# styxrpc_carrier_take_until

[English](carrier_take_until.md) · [Заголовок](../include/styxrpc/named_srecord.h) · [Реализация](../src/named_channel_client.c) · [Именованная служба](named_channel.ru.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_carrier_take_until(struct StyxClient *session,
    const unsigned char token[STYXRPC_CARRIER_TICKET], unsigned char **bytes,
    size_t *size, StyxRpcVfsFile **lease, StyxRpcNamedStop stop, void *state);
```

Погашает 24-байтовый жетон через сессию реестра-владельца. При `STYXRPC_IO_OK` освободите bytes через `free` и закройте lease через `styxrpc_vfs_close`. Буфер содержит исходные size байтов. Откройте самостоятельные ссылки до закрытия lease. Вызов может ожидать Styx I/O. Необязательный stop заимствует state. При ошибке или отмене выходы сохраняются. После погашения в реестре повторить приём жетона нельзя.
