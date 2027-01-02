# styxrpc_vfs_file_watch_byte

[English](vfs_file_watch_byte.md) · [API](../include/styxrpc/vfs_client.h) · [Реализация](../src/vfs_client.c)

```c
#include "styxrpc/vfs_client.h"
StyxRpcIoOutcome styxrpc_vfs_file_watch_byte(StyxRpcVfsFile *file, uint64_t offset,
    unsigned char *byte, size_t *used, StyxRpcVfsStop stop, void *state);
```

Ждёт один байт по смещению offset на заимствованном открытом fid чтения с
поддержкой watch. Передайте доступные для записи byte и used, сериализуйте
операции file. Необязательный предикат stop получает state. Обычный срок RPC
не действует; повторов чтения и резервного опроса нет. При STYXRPC_IO_OK
used равно нулю при EOF или единице при получении byte. При STYXRPC_IO_CANCELLED
закройте точный fid, не повторяйте чтение. Неподдерживаемая, неверная или
неудачная операция возвращает ошибку, байт не подтверждён. Владение fid,
его срок жизни и отслеживание смещения остаются за вызывающим кодом.
[Обычное чтение](vfs_file_read_until.ru.md).
