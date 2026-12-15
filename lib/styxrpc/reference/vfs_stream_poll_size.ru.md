# styxrpc_vfs_stream_poll_size

[English](vfs_stream_poll_size.md) · [Потоки VFS](../VFS_STREAMS.ru.md)

Подключите `<styxrpc/vfs_stream.h>` и библиотеку `StyxRpc::launch`.

```c
StyxRpcStreamResult styxrpc_vfs_stream_poll_size(StyxRpcVfsStream *stream, size_t *size);
```

Опросить заимствованный `stream` из владеющего им потока. При
`STYXRPC_STREAM_OK` записать объявленный положительный размер файла в
байтах в `size`. Пока файл открывается, выдаётся
`STYXRPC_STREAM_PENDING` и `size` сохраняется. Ошибка открытия даёт
`STYXRPC_STREAM_NOT_FOUND`, ошибка обмена метаданными —
`STYXRPC_STREAM_ERROR`, недопустимый размер — `STYXRPC_STREAM_INVALID`.
При ошибке `size` сохраняется. Опрос не выполняет протокольных операций.

[Заголовок](../include/styxrpc/vfs_stream.h) · [Исходник](../src/vfs_stream.c)
