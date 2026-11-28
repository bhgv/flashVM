# styxrpc_module_ref_names_at_until

[Русский](module_ref_names_at_until.ru.md) · [Declaration](../include/styxrpc/module_client.h#L123) · [ADT metadata](../REF_NAMES.md)

Read and verify optional ADT field names from an already held module directory.

## Syntax

```c
#include <styxrpc/module_client.h>
StyxRpcStatus styxrpc_module_ref_names_at_until(struct StyxFid *directory,
    StyxRpcRefNames *out, StyxRpcModuleStop stop, void *state);
```

`StyxRpc::launch`

## Parameters and result

`directory` is a borrowed unopened module fid. `out` receives the verified file on `STYXRPC_OK`, or a zero view when its walk is refused. The caller frees a nonempty `out->bytes` using `free((void *)out->bytes)`. `stop(state)` is an optional polling callback on the calling thread. The function synchronously walks, opens, reads and closes its own fids. It returns `STYXRPC_CANCELLED` when stopped and `STYXRPC_INVALID` for an invalid descriptor, failed read, allocation failure or an invalid present file. Errors leave `out` unchanged.

Use the same held directory for the corresponding calls. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
