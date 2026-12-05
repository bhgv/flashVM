# styxclientfidiounit

[Русский](styxclientfidiounit.ru.md) · [API index](../index.md)

```c
#include <styx/client/client.h>

size_t styxclientfidiounit(const StyxFid *fid);
```

Link `Styx::client` in the hosted SDK. Pass a borrowed open `fid` and keep
it alive through the call. The result is the data capacity in bytes for
one `Tread` or `Twrite`. The client subtracts the reserved Styx header
space from negotiated `msize` and applies any smaller nonzero `iounit`
returned by `Ropen` or `Rcreate`.

The function returns zero for NULL or an unopened fid. Open sets the limit
for the lifetime of the fid. The function performs no I/O, copies no data
and takes no ownership. Serialize open and close with users of the fid.

For example, size a read buffer for an open message port using this
capacity and process the count acknowledged by the read.

[Declaration](../../client/client.h) · [Implementation](../../client/fid.c) · [Read operation](styxclientread.md)
