# styxrpc_ref_names_method

[Русский](ref_names_method.ru.md) · [Declaration](../include/styxrpc/ref_names.h#L67) · [ADT metadata](../REF_NAMES.md)

Select the checked field-map view of one exact export.

## Syntax

```c
#include <styxrpc/ref_names.h>
StyxRpcRefNames styxrpc_ref_names_method(StyxRpcRefNames file,
    const char *name, uint32_t signature);
```

`StyxRpc::rpc`

## Parameters and result

`file` is validated metadata. `name` is an exact NUL-terminated export name and `signature` its compiled identity. The returned view borrows the file bytes. A missing export or signature yields an empty view.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
