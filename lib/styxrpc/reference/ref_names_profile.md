# styxrpc_ref_names_profile

[Русский](ref_names_profile.ru.md) · [Declaration](../include/styxrpc/ref_names.h#L60) · [ADT metadata](../REF_NAMES.md)

Check the optional file against the matching compiled interface.

## Syntax

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_profile(StyxRpcRefNames file,
    const void *profile, size_t size);
```

`StyxRpc::rpc`

## Parameters and result

`file` holds the complete metadata. `profile` with byte length `size` is the held directory's `.interface`. Return 1 for valid, unique matching exports and 0 for a malformed file, duplicate export, or mismatch with the offered signature or type shapes. The caller retains both inputs.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
