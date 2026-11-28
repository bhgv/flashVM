# styxrpc_ref_names_same

[Русский](ref_names_same.ru.md) · [Declaration](../include/styxrpc/ref_names.h#L82) · [ADT metadata](../REF_NAMES.md)

Compare the local name layout of two occurrences of one type shape.

## Syntax

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_same(StyxRpcRefNames sites, unsigned first,
    unsigned second, size_t width);
```

`StyxRpc::rpc`

## Parameters and result

`sites` is the method's checked map. `first` and `second` identify the two positions. `width` is the length of the already matched type token, including the complete nested extent. Return 1 when all names at corresponding relative positions match, or 0 on a difference. Use this check before sharing a named object between two ref positions.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
