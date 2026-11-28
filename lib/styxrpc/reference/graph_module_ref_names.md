# styxrpc_graph_module_ref_names

[Русский](graph_module_ref_names.ru.md) · [Declaration](../include/styxrpc/graph_module.h#L59) · [ADT metadata](../REF_NAMES.md)

Attach an immutable field map to a prepared C graph or channel provider.

## Syntax

```c
#include <styxrpc/graph_module.h>
StyxRpcStatus styxrpc_graph_module_ref_names(StyxRpcGraphModule *module,
    StyxRpcRefNames file);
```

`StyxRpc::serve`

## Parameters and result

`module` is an initialized graph module, or the `graph` member of an initialized channel module. Call before starting its dispatcher. `file` supplies complete metadata bytes borrowed through server destruction, or an empty view to remove the advertisement during setup. `STYXRPC_OK` installs the view and `STYXRPC_INVALID` preserves the previous state. Graph or channel module storage must be rebuilt with the updated SDK header.

Configure the borrowed view on the owner before serving. [C provider example](../tests/ref_names.c) · [DisVM client example](../examples/disvm/live_stage_client.c)
