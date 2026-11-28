# styxrpc_ref_names_open

[Русский](ref_names_open.ru.md) · [Declaration](../include/styxrpc/ref_names.h#L41) · [ADT metadata](../REF_NAMES.md)

Start iteration at the first record of an `.ref-names` file.

## Syntax

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_open(StyxRpcRefNames file, StyxRpcRefNames *cursor);
```

`StyxRpc::rpc`

## Parameters and result

`file` points to the complete immutable file. `cursor` receives the range after the version marker. Keep `file.bytes` alive while iterating. The function returns 1 on success, or 0 for a missing marker, an empty table, or an invalid extent. A refusal preserves `cursor`.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
