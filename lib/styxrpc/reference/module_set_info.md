# styxrpc_module_set_info

[Русский](module_set_info.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/module.h#L69) · [Implementation](../src/module.c#L283)

```c
#include <styxrpc/module.h>

StyxRpcStatus styxrpc_module_set_info(StyxRpcModule *module, StyxRpcDisBytes info);
```

Link `StyxRpc::serve`.

## Parameters

`module` is an owned module built with `styxrpc_module_create`. Use `info.data` and `info.size` for the complete description bytes without the footer. A size of 0 removes a previous description. Match the declaration to the methods and types configured for the module.

## Result and lifetime

`STYXRPC_OK` copies the valid block or removes the old one. `STYXRPC_INVALID` leaves the previous state in place on an invalid argument, malformed block, or allocation failure. On success a nonempty block is served as `.module-info` with mode `0444`. The creator owns the input and can release it immediately. Use only before the module begins serving, with no concurrent dispatch or open fids. The copy is released by `styxrpc_module_destroy`.

## Example

```c
StyxRpcDisBytes info = {description_bytes, description_size};
if (styxrpc_module_set_info(module, info) != STYXRPC_OK)
{
    /* Do not start the service with a refused description. */
}
```

[See also](module_info_at_until.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
