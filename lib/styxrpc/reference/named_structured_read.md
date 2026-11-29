# styxrpc_named_structured_read

[Русский](named_structured_read.ru.md)

[Wire format](named_channel.md#structured-graph-with-live-slots) · [Declaration](../include/styxrpc/named_cell.h#L46) · [Implementation](../src/named_structured_wire.c#L86)

Link `StyxRpc::rpc`.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_structured_read(const void *frame, size_t size, StyxRpcNamedField *snapshot,
    StyxRpcNamedAttachment *attachments, size_t capacity, size_t *count);
```


Parse one complete `frame` of `size` bytes, starting with tag 11. Supply
non-null outputs `snapshot`, `attachments` and `count`. The array has
room for `capacity` descriptors. Return 1 and publish all outputs on
success. Return 0 and preserve outputs if the frame is incomplete, too
large, has an invalid snapshot or selector, or exceeds capacity.
All returned spans borrow the input frame. This codec validates wire
structure. Bind the slots and validate their applicability to the
decoded graph in the consumer VM. It performs no I/O or pinning.

```c
StyxRpcNamedField graph;
StyxRpcNamedAttachment items[STYXRPC_NAMED_ATTACHMENTS];
size_t count;
int valid = styxrpc_named_structured_read(frame, size, &graph,
    items, STYXRPC_NAMED_ATTACHMENTS, &count);
```

Keep the reader fid idle while adopting the named cell references you plan
to retain. The transfer pins can end when the fid performs its next
operation. [Registry fixture](../tests/named_cell.c).
