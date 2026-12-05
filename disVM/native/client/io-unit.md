# styxclientfidiounit

[Русский](io-unit.ru.md) · [Client overview](README.md) · [Declaration](client.h)

```c
#include "client.h"

size_t styxclientfidiounit(const StyxFid *fid);
```

Link `styx_client`. Pass a retained fid that you own or borrow. The result
is the maximum number of data bytes for one `Tread` or `Twrite` on that
fid. It equals the negotiated `msize` minus the reserved Styx header
space, capped by a nonzero `iounit` returned by `Ropen` or `Rcreate`.
The function returns zero for `NULL` or an unopened fid.

Call after successful open or create. Keep the fid alive during the call.
The limit is fixed when the fid opens. This function performs no Styx
operation and takes no ownership. Each read or write reports the actual
count separately. A short transfer uses only the returned bytes.

To size a receive buffer, take the result after opening the receiving
fid. If that buffer is used for a queued stream, give the decoder just
the acknowledged prefix of each read. [UniBus stream](../terminal/README.md)
