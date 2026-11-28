# styxrpc_ref_names_site

[Русский](ref_names_site.ru.md) · [Declaration](../include/styxrpc/ref_names.h#L74) · [ADT metadata](../REF_NAMES.md)

Read the field names at a position in an export's call shape.

## Syntax

```c
#include <styxrpc/ref_names.h>
unsigned styxrpc_ref_names_site(StyxRpcRefNames sites, unsigned position,
    const char *fields[STYXRPC_REF_NAMES_FIELDS]);
```

`StyxRpc::rpc`

## Parameters and result

`sites` borrows a method's checked map. `position` is a byte offset in the argument shape, or an offset plus `STYXRPC_REF_NAMES_RESULT` for the result. `fields` must have space for eight borrowed pointers. The number written is the return value. Zero means no site, and leaves the outputs unchanged.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
