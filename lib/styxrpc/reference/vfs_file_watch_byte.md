# styxrpc_vfs_file_watch_byte

[Русский](vfs_file_watch_byte.ru.md) · [API](../include/styxrpc/vfs_client.h) · [Implementation](../src/vfs_client.c)

```c
#include "styxrpc/vfs_client.h"
StyxRpcIoOutcome styxrpc_vfs_file_watch_byte(StyxRpcVfsFile *file, uint64_t offset,
    unsigned char *byte, size_t *used, StyxRpcVfsStop stop, void *state);
```

Wait for a single byte at offset on a borrowed, opened read fid supporting
watch reads. Supply writable byte and used outputs and serialize operations on
file. The optional stop predicate receives state. The operation has no ordinary
RPC deadline and does not replay a read or fall back to polling. On
STYXRPC_IO_OK, used is zero at EOF or one with the received byte. On
STYXRPC_IO_CANCELLED, close the exact fid rather than retrying. Unsupported,
invalid or failed transfers return a non-success outcome; no byte is confirmed.
The caller owns the fid, its lifetime and its offset.
[Ordinary bounded reads](vfs_file_read_until.md).
