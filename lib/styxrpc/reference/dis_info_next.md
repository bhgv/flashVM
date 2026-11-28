# styxrpc_dis_info_next

[Русский](dis_info_next.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/dis_interface.h#L104) · [Implementation](../protocol/dis_interface.c#L130)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_next(StyxRpcDisBytes *cursor, StyxRpcDisBytes source,
    StyxRpcDisSymbol *out);
```

Link `StyxRpc::rpc`.

## Parameters

Initialize `*cursor` with `info.members` from a validated description. Pass that description's `info.source` and a writable `out`. Each successful step advances the cursor by one entry, preserving encoded order.

## Result and lifetime

Returns 1 for a member, 0 at the end and −1 for an invalid cursor, arguments or record. On 0 or −1 it keeps the cursor and output unchanged. Member name, source and value all borrow the original buffer. Each concurrent enumeration uses its own cursor.

This operation uses memory only, with no allocation or I/O. Keep the input stable through the call.

## Example

```c
StyxRpcDisBytes cursor = info.members;
StyxRpcDisSymbol symbol;
while (styxrpc_dis_info_next(&cursor, info.source, &symbol) == 1)
{
    /* Consume symbol.name.data and symbol.name.size together. */
}
```

[See also](dis_info_find.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
