# styxrpc_named_diagnostics_fetch

[English](named_diagnostics_fetch.md) · [Объявление](../include/styxrpc/diagnostics.h) · [Клиент](../src/named_channel_client.c) · [Руководство](../DIAGNOSTICS.ru.md)

```c
#include <styxrpc/diagnostics.h>
StyxRpcIoOutcome styxrpc_named_diagnostics_fetch(struct StyxClient *session,
    unsigned char **bytes, size_t *size);
```

Подключите `StyxRpc::launch`. Передайте подключённую `session` и выходы
`bytes` и `size`. В реестре должны быть включены замеры. Вызов открывает
временный управляющий fid `/.channels`, читает снимок и закрывает fid.
Снимок не создаёт операцию отправки или приёма канала.

При `STYXRPC_IO_OK` в `bytes` возвращается буфер со строкой UTF-8 и
переводом строки в конце, в `size` её длина в байтах. После чтения
вызовите `free(*bytes)`. Сбой открытия, отказ реестра или обрыв транспорта
возвращают соответствующий `StyxRpcIoOutcome` и сохраняют выходы.
Вызов ждёт ответы Styx. Выполняйте его из независимого участника.
Владелец этой сессии может читать снимок реестра напрямую.

```c
unsigned char *report;
size_t length;
if (styxrpc_named_diagnostics_fetch(session, &report, &length) == STYXRPC_IO_OK)
{
    fwrite(report, 1, length, stderr);
    free(report);
}
```

[Локальный снимок](named_diagnostics_read.ru.md) · [Запускаемый сценарий C](../tests/flashvm/named_buffer_sdk.c)
