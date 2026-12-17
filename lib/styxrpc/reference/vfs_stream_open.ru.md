# styxrpc_vfs_stream_open

[English](vfs_stream_open.md) · [Потоки VFS](../VFS_STREAMS.ru.md)

Подключите `<styxrpc/vfs_stream.h>` и библиотеку `StyxRpc::launch`.

```c
StyxRpcStreamResult styxrpc_vfs_stream_open(struct StyxClient *session, const char *relative,
    size_t limit, StyxRpcVfsStream **out);
```

Поставить фоновое открытие в смонтированную мультиплексную или последовательную сессию
`session`. Сессия и `relative` заимствуются на время вызова. Путь задаётся
относительно корня подключения и проходит обычные проверки VFS. `limit` —
положительный максимальный размер файла в байтах. Для пустого файла
работник подтверждает EOF на открытом fid. При `STYXRPC_STREAM_OK`
в `out` выдаётся собственный поток. Работник удерживает сессию и копию пути.

Вызовите `poll_size`, чтобы узнать результат открытия и размер. Закройте
дескриптор через `close` даже при последующей ошибке открытия. Неверные
аргументы дают `STYXRPC_STREAM_INVALID`. Нехватка памяти или места для работника
даёт `STYXRPC_STREAM_NO_MEMORY`. При ошибке `out` сохраняется. Вызов
не ждёт обмена по сети либо освобождения места.

[Заголовок](../include/styxrpc/vfs_stream.h) · [Исходник](../src/vfs_stream.c)
