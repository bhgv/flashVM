# styxrpc_dis_info_find

[Русский](dis_info_find.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/dis_interface.h#L109) · [Implementation](../protocol/dis_interface.c#L213)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_find(const StyxRpcDisInfo *info, const char *name,
    size_t length, StyxRpcDisSymbol *out);
```

Link `StyxRpc::rpc`.

## Parameters

`info` has valid views from a parsed block. `name` points to the counted UTF-8 identifier with `length` bytes, including any ADT qualifier such as `Entry.Initial`. Pass a writable `out`. Lookup is case-sensitive and a match fills the kind, value type, name, source and value views.

## Result and lifetime

Returns 1 on a match or 0 for an absent name or invalid input. On 0 the output stays unchanged. Run it while the parsed buffer is alive. A value type of zero describes a symbol without an evaluated scalar value.

This operation uses memory only, with no allocation or I/O. Keep the input stable through the call.

## Example

```c
StyxRpcDisSymbol symbol;
if (styxrpc_dis_info_find(&info, "Entry.Initial", sizeof("Entry.Initial") - 1, &symbol))
{
    /* Read the value using its explicit byte size and type. */
}
```

[See also](dis_info_next.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
