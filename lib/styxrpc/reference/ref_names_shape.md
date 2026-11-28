# styxrpc_ref_names_shape

[Русский](ref_names_shape.ru.md) · [Declaration](../include/styxrpc/ref_names.h#L53) · [ADT metadata](../REF_NAMES.md)

Verify the complete name map of one method against its shapes.

## Syntax

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_shape(StyxRpcRefNames sites,
    const char *arguments, const char *result);
```

`StyxRpc::rpc`

## Parameters and result

`sites` is the field-map view of one method. `arguments` and `result` are complete, validated NUL-terminated call shapes. The function returns 1 when required reference sites and any optional value-ADT sites carry valid names and field counts in shape order. It returns 0 for a missing reference site, an extra site or a malformed map. Inputs remain borrowed.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
