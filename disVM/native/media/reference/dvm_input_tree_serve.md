# dvm_input_tree_serve

[Русский](dvm_input_tree_serve.ru.md) · [DVI1](../INPUT.md)

## Syntax

```c
#include "input_tree.h"
StyxRpcServer *dvm_input_tree_serve(DvmInputTree *tree, struct RemotePhy *phy);
```

CMake: disvm_input_tree (C99, hosted StyxRpc::serve).

## Contract

tree is borrowed until server destruction. phy is an owned connected transport consumed on every outcome. Returns an owned server or NULL on setup failure. One server per tree, owner calls this and then styxrpc_server_step. Data reads are deferred and cancellable; open/close must be bounded.

## Example

```c
StyxRpcServer *server = dvm_input_tree_serve(tree, phy);
if (!server) return 1;
while (styxrpc_server_step(server)) {}
styxrpc_server_destroy(server);
```

[Runnable example](../tests/input_fixture.c) · [Header](../input_tree.h) · [Implementation](../input_tree.c)
