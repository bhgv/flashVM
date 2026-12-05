# styxfileupload

[Русский](STYXFILEUPLOAD.ru.md) · [API](API.md)

```c
#include "dis_upload.h"

int styxfileupload(StyxClient *client, const char *name, uint64_t size,
    StyxDisUploadRead read, void *state);
```

In the native DisVM Styx client library, this function streams a file into a
peer's [RAM directory](RAM-FILES.md).

| Parameter | Meaning |
| --- | --- |
| `client` | Borrowed attached client on the delegated DisVM session |
| `name` | New UTF-8 basename in the receiver's directory |
| `size` | Exact byte count, including zero |
| `read` | Callback filling a borrowed buffer up to its capacity and returning the actual count. A return of zero before the declared extent ends refuses the upload. For a zero-byte file the callback can be NULL. |
| `state` | Borrowed callback context through the call |

Returns `1` after the final confirmed write, `0` for a refused open,
invalid input or a short source, and `-1` for an unconfirmed write
including a Styx error after submission. The function can block on the
callback and Styx I/O. It owns and closes its private fid and keeps client
ownership with the caller. The receiver publishes the complete file under the
chosen name. An ambiguous last write requires checking that name before a
retry. Configure the receiving native DisVM with `--receive-files`.

[C file example](upload.c) · [Name validation](STYXFILEUPLOADNAME.md) · [Implementation](../../native/client/dis_upload.c)
