# dvm_pcm_tree_destroy

[Русский](dvm_pcm_tree_destroy.ru.md) · [API](../REFERENCE.md)

Free an immutable publication after server teardown.

## Syntax

```c
#include "pcm_tree.h"

void dvm_pcm_tree_destroy(DvmPcmTree *tree);
```

Library: `disvm_pcm_tree`.

## Contract

tree: owned publication or NULL. No result or hardware I/O; free metadata only. Call after all borrowing servers/fids/workers have retired. Does not free driver/state.

## Example fragment

```c
dvm_pcm_tree_destroy(tree);
```

[Build and availability](../README.md) · [Working example](../TUTORIAL.md)
