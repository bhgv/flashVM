# styxrpc_vfs_stream_read

[English](vfs_stream_read.md) · [Потоки VFS](../VFS_STREAMS.ru.md)

Подключите `<styxrpc/vfs_stream.h>` и библиотеку `StyxRpc::launch`.

```c
StyxRpcStreamResult styxrpc_vfs_stream_read(StyxRpcVfsStream *stream, size_t offset,
    void *bytes, size_t capacity, size_t *used);
```

Запустить или получить одно чтение заимствованного `stream` из
владеющего им потока. `offset` равен числу уже выданных байтов. В `bytes`
можно записать `capacity` байтов во время вызова. Работник не удерживает
указатель. Размер следующего чтения ограничен `capacity`, остатком файла
и единицей ввода-вывода открытого fid.

При `STYXRPC_STREAM_OK` копируются подтверждённые байты, их число
записывается в `used`. Нулевое число означает подтверждённый EOF. После
`STYXRPC_STREAM_PENDING` сохраните смещение и предоставьте буфер на
запрошенную порцию. Меньший буфер допустим, если подтверждённый ответ
помещается. Неверное смещение, указатель или недостаточная ёмкость дают
`STYXRPC_STREAM_INVALID`. Сбой чтения, ранний EOF и байты за объявленной
длиной дают `STYXRPC_STREAM_ERROR`. Ожидание и ошибки сохраняют выходы.
Опрос не выполняет протокольных операций.

[Заголовок](../include/styxrpc/vfs_stream.h) · [Исходник](../src/vfs_stream.c)
