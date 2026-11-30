# styxrpc_carrier_reserve_until

[English](carrier_reserve_until.md) · [Заголовок](../include/styxrpc/named_srecord.h) · [Реализация](../src/named_channel_client.c) · [Именованная служба](named_channel.ru.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_carrier_reserve_until(struct StyxClient *session,
    const void *frame, size_t size, unsigned char token[STYXRPC_CARRIER_TICKET],
    StyxRpcNamedStop stop, void *state);
```

Передайте сессию реестра-владельца и полную запись класса 2 по [styxrpc_named_carrier_class](named_carrier_class.ru.md). Реестр копирует size байтов и удерживает ссылки записи. При `STYXRPC_IO_OK` token получает 24 байта непрозрачного жетона. Передайте их в записи с тегом 17 и погасите в том же реестре. Неиспользованный жетон сбрасывается через [styxrpc_carrier_drop](carrier_drop.ru.md). Вызов может ожидать Styx I/O. Необязательный stop заимствует state. Неверный вход, устаревшая ссылка, заполненный реестр, отмена или ошибка I/O оставляют token без изменений.
