# dvm_camera_tree_destroy

[Русский](dvm_camera_tree_destroy.ru.md) · [Camera](../CAMERA.md)

## Syntax

```c
#include "camera_tree.h"
void dvm_camera_tree_destroy(DvmCameraTree *tree);
```

CMake target: disvm_camera_tree (C99, hosted StyxRpc::serve).

## Contract

Release the owned immutable tree after destroying every borrowing server. NULL is accepted. No device handle, driver table or configuration is freed here: the server closes each live fid (including cancelled workers) before destruction, and driver state remains caller-owned. Never destroy the tree while a server or deferred callback still borrows it. No result or further use of tree after return.

## Example

```c
styxrpc_server_destroy(server);
dvm_camera_tree_destroy(tree);
```

[Complete runnable example](../tests/camera_fixture.c) · [Header](../camera_tree.h) · [Implementation](../camera_tree.c)
