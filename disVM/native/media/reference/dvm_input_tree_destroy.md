# dvm_input_tree_destroy

[Русский](dvm_input_tree_destroy.ru.md) · [DVI1](../INPUT.md)

## Syntax

```c
#include "input_tree.h"
void dvm_input_tree_destroy(DvmInputTree *tree);
```

CMake: disvm_input_tree (C99, hosted StyxRpc::serve).

## Contract

tree is an owned tree or NULL. Call only after server destruction and retirement of all deferred requests. Releases the tree, not borrowed driver/state. Does not block; never repeat with the former non-NULL pointer.

## Example

```c
styxrpc_server_destroy(server);
dvm_input_tree_destroy(tree);
```

[Runnable example](../tests/input_fixture.c) · [Header](../input_tree.h) · [Implementation](../input_tree.c)
