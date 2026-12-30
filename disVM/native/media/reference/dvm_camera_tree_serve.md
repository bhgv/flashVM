# dvm_camera_tree_serve

[Русский](dvm_camera_tree_serve.ru.md) · [Camera](../CAMERA.md)

## Syntax

```c
#include "camera_tree.h"
StyxRpcServer *dvm_camera_tree_serve(DvmCameraTree *tree, struct RemotePhy *phy);
```

CMake target: disvm_camera_tree (C99, hosted StyxRpc::serve).

## Contract

Bind the immutable tree to a connected, authorized transport. tree remains borrowed; phy ownership is consumed on every outcome, including NULL tree or server failure. Returns an owned StyxRpcServer or NULL. Run styxrpc_server_step on its owner; destroy the server before the tree. Live camera data reads are deferred and cancellable. Control callbacks are ordinary owner-side operations. No hardware is opened until a read-only data fid is admitted. No VM pointers, new messages or network discovery.

## Example

```c
StyxRpcServer *server = dvm_camera_tree_serve(tree, phy);
if (server) {
    while (styxrpc_server_step(server)) { }
    styxrpc_server_destroy(server);
}
dvm_camera_tree_destroy(tree);
```

[Complete runnable example](../tests/camera_fixture.c) · [Header](../camera_tree.h) · [Implementation](../camera_tree.c)
