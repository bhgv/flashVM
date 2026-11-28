# styxrpc_ref_names_next

[Русский](ref_names_next.ru.md) · [Declaration](../include/styxrpc/ref_names.h#L46) · [ADT metadata](../REF_NAMES.md)

Read one record and advance an open metadata cursor.

## Syntax

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_next(StyxRpcRefNames *cursor, StyxRpcRefNamesEntry *entry);
```

`StyxRpc::rpc`

## Parameters and result

`cursor` comes from the file opener. `entry` receives the compiled name, signature, site list, and complete record. Return values are 1 for a record, 0 at EOF, and -1 for malformed entry framing. EOF and refusal preserve both the cursor and the output. All fields borrow the file bytes.

The operation works on local bytes without allocation or network waits. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
