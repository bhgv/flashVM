# styxrpc_named_open_srecord_until

[English](named_open_srecord_until.md) · [Header](../include/styxrpc/named_srecord.h) · `StyxRpc::launch`

```c
StyxRpcIoOutcome styxrpc_named_open_srecord_until(struct StyxClient *session,
    const char *path, unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);
```

Передайте подключённую `session`, абсолютный `path`, ёмкость FIFO 0–8 и место для `out`. Ноль означает встречу отправителя с получателем. Необязательная функция `stop` заимствует `state` до возврата. Все участники одного имени задают одинаковую ёмкость.

При успехе `out` получает собственный fid для закрытия через `styxrpc_vfs_close`. При отказе или отмене временный fid закрывается, выход остаётся прежним. Обычные send и recv передают полную запись.
[Протокол подключения](named_channel.ru.md#подключение-с-буфером) · [Пример](../tests/flashvm/NAMED_BUFFER.ru.md)
