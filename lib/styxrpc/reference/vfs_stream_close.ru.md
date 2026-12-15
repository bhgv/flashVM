# styxrpc_vfs_stream_close

[English](vfs_stream_close.md) · [Потоки VFS](../VFS_STREAMS.ru.md)

Подключите `<styxrpc/vfs_stream.h>` и библиотеку `StyxRpc::launch`.

```c
void styxrpc_vfs_stream_close(StyxRpcVfsStream *stream);
```

Поглотить дескриптор вызывающего `stream`. `NULL` допустим. Вызов возвращается
сразу. В мультиплексной сессии работник отправляет `Tflush` перед закрытием fid.
В последовательной сессии он ждёт завершения текущего запроса в пределах
тайм-аута транспорта, игнорирует ответ и закрывает fid. После очистки работник
освобождает свою ссылку на сессию. Дескриптор перестаёт действовать при возврате.

[Заголовок](../include/styxrpc/vfs_stream.h) · [Исходник](../src/vfs_stream.c)
