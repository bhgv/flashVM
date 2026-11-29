# styxrpc_named_open_nested_srecord_until

[English](named_open_nested_srecord_until.md) · [Заголовок](../include/styxrpc/named_srecord.h)

```c
StyxRpcIoOutcome styxrpc_named_open_nested_srecord_until(struct StyxClient *session,
    const char *path, unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);
```

Открыть порт с полными дочерними записями. Передайте подключённый `session`, абсолютный `path` и `slots` от 0 до 8. Функция остановки заимствует `state` до возврата. У всех участников совпадают профиль и ёмкость. При успехе `out` получает порт для `styxrpc_vfs_close`. При отказе или отмене `out` сохраняется. Линкуйте `StyxRpc::launch`.
