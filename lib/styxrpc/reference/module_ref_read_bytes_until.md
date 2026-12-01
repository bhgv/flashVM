# styxrpc_module_ref_read_bytes_until

[Русский](module_ref_read_bytes_until.ru.md)

[Module references](module_refs.md) · [Declaration](../include/styxrpc/module_ref.h#L61) · [Implementation](../src/variable_ref_client.c#L104)

Link `StyxRpc::launch`.

```c
#include <styxrpc/module_ref.h>

StyxRpcIoOutcome styxrpc_module_ref_read_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    void *bytes, size_t capacity, size_t *used, StyxRpcVfsStop stop, void *state);
```


Read one complete value from offset zero on the exact `file` returned
by [open_remote](module_ref_open_remote.md). Pass the descriptor's
`kind`, a writable `bytes` buffer with `capacity` bytes, and a required
`used` output. Fixed-width kinds require their full extent. A string buffer
can have as few as three bytes for the tag and count. The complete encoded
value must fit in one reply. Use the [published extent](module_ref_value_size.md)
to hold any supported string.
`stop` may be NULL. Otherwise the caller's function is polled with
borrowed `state` while waiting.

`STYXRPC_IO_OK` publishes the validated bytes and actual length.
A missing argument or insufficient buffer yields `STYXRPC_IO_NOT_OPEN`.
An acknowledged refusal, such as a complete string exceeding the buffer,
returns `STYXRPC_IO_FAILED` and the fid can be used again. An interrupted
remote read can return `STYXRPC_IO_CANCELLED`. Outputs are changed only
on success. Serialize all use of the supplied fid. The caller retains
and closes it, including after cancellation.

```c
unsigned char bytes[STYXRPC_MODULE_REF_STRING_SIZE];
size_t used;
StyxRpcIoOutcome status = styxrpc_module_ref_read_bytes_until(
    file, STYXRPC_MODULE_REF_STRING, bytes, sizeof(bytes), &used, NULL, NULL);
```

At success, decode the tag and the first two count bytes before using the
UTF-8 payload. The [socket example](../tests/module_ref_scalar.inc) reads
and verifies both a two-byte text and a nil reply.
