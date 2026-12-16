# styxrpc_cell_graph

[Русский](cell_graph.ru.md) · [Declaration](../include/styxrpc/named_cell.h) · [Implementation](../src/named_cell_wire.c)

Validate the complete frame of a non-null authored cell snapshot and
borrow its graph bytes.

```c
#include <styxrpc/named_cell.h>

int styxrpc_cell_graph(const void *frame, size_t size,
    uint64_t *serial, StyxRpcNamedField *graph);
```

| Argument | Contract |
| --- | --- |
| `frame`, `size` | Borrowed frame including the tag and serial. |
| `serial` | Optional output for the nonzero issued serial. |
| `graph` | Optional output for the FVMG range borrowed from `frame`. |

Returns one for an authored graph with a valid tag, serial, counted
FVMG envelope and checksum. Returns zero for null and for malformed
frames. On failure it preserves both outputs. The caller must keep
`frame` alive while using `graph->bytes`. The receiving VM checks the
graph body and its own class bindings. The function performs no Styx I/O.

[Creation and write policy](cell_create_typed_until.md) · [SDK tests](../tests/named_authored_cell.inc)
