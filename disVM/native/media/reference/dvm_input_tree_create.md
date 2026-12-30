# dvm_input_tree_create

[Русский](dvm_input_tree_create.ru.md) · [DVI1](../INPUT.md)

## Syntax

```c
#include "input_tree.h"
DvmInputTree *dvm_input_tree_create(const DvmInputDriver *driver, void *state, unsigned contacts);
```

CMake: disvm_input_tree (C99, hosted StyxRpc::serve).

## Contract

All three driver callbacks are required. state is borrowed until destroy; NULL is allowed if the driver supports it. contacts is the exact maximum simultaneous touches, 0–16. Returns an owned tree or NULL on invalid arguments/allocation failure. No device open or I/O.

## Example

```c
DvmInputTree *tree = dvm_input_tree_create(&driver, state, 2);
if (!tree) return 1;
```

[Runnable example](../tests/input_fixture.c) · [Header](../input_tree.h) · [Implementation](../input_tree.c)
