# styxrpc_named_carrier_value

[Русский](named_carrier_value.ru.md) · [Named frames](named_channel.md) · [Declaration](../include/styxrpc/named_cell.h) · [Implementation](../src/named_structured_wire.c)

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_carrier_value(const void *frame, size_t size);
```

Borrow `frame` for the call and validate `size` bytes of one typed byte-array message. The length must be 1 through `STYXRPC_NAMED_CARRIER_MAX` (8192) bytes. Return 1 for an admitted scalar/value envelope, an exact module reference (tag 9), or a structured graph whose attachments are all exact module references (tag 11). Return 0 for malformed input or a registry-cell attachment. It performs no I/O or allocation, and checks descriptor syntax and bounds. The opening VM checks the actual session scope, permissions and Qid, and validates decoded graph data.

```c
if (styxrpc_named_carrier_value(frame, size))
{
    /* Offer these same bytes as an array of byte in the typed channel. */
}
```

[Typed byte channel](../../../flashVM/doc/STYX_RPC_BYTE_CHANNEL.md)
