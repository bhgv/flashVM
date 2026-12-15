# styxrpc_vfs_stream_close

[English](vfs_stream_close.md) · [Потоки VFS](../VFS_STREAMS.ru.md)

Подключите `<styxrpc/vfs_stream.h>` и библиотеку `StyxRpc::launch`.

```c
void styxrpc_vfs_stream_close(StyxRpcVfsStream *stream);
```

Поглотить дескриптор вызывающего `stream`. `NULL` допустим. Работник
получает отмену ожидающего открытия или чтения, самостоятельно освобождает
fid и ссылку на сессию. Вызов возвращается без ожидания работника и ответов
на flush и clunk. После закрытия дескриптор повторно не используется.

[Заголовок](../include/styxrpc/vfs_stream.h) · [Исходник](../src/vfs_stream.c)
