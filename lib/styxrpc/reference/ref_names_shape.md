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

`sites` is the field-map view of one method. `arguments` and `result` are complete, validated NUL-terminated call shapes. The function returns 1 when every ref offset, count and name sequence is valid. It returns 0 for missing, extra or malformed sites. Inputs remain borrowed.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
