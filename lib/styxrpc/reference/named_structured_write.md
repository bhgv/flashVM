# styxrpc_named_structured_write

[Русский](named_structured_write.ru.md)

[Wire format](named_channel.md#structured-graph-with-live-slots) · [Declaration](../include/styxrpc/named_cell.h#L54) · [Implementation](../src/named_structured_wire.c#L154)

Link `StyxRpc::rpc`.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_structured_write(const StyxRpcNamedField *snapshot, const StyxRpcNamedAttachment *attachments,
    size_t count, void *frame, size_t capacity, size_t *size);
```


Encode one detached `snapshot` and `count` live `attachments` with
typed paths. The snapshot is a complete named FVMG value and each
attachment supplies a zero-token selector plus an exact reference. All
inputs are borrowed. Count is 1 through 64. The frame fits in 65,536
bytes. Call with NULL `frame` and zero `capacity` to measure it. For
encoding, pass a writable buffer of at least the measured capacity,
disjoint from all input spans. Return 1 and set `size` in bytes on
success. On invalid input or insufficient capacity, return 0 without
changing the caller's output. This operation does no I/O or pinning.

```c
size_t needed;
if (styxrpc_named_structured_write(&snapshot, items, count, NULL, 0, &needed) &&
    needed <= capacity) {
    int valid = styxrpc_named_structured_write(&snapshot, items, count,
        buffer, capacity, &needed);
    /* Submit buffer only when valid is 1. */
}
```

Keep source publications available through the matching operation.
[Registry fixture](../tests/named_cell.c).
