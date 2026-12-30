# dvm_camera_tree_create

[Русский](dvm_camera_tree_create.ru.md) · [Camera](../CAMERA.md)

## Syntax

```c
#include "camera_tree.h"
DvmCameraTree *dvm_camera_tree_create(const DvmCameraDriver *driver, void *state,
    unsigned width, unsigned height);
```

CMake target: disvm_camera_tree (C99, hosted StyxRpc::serve).

## Contract

Create an immutable publication before any device opens. driver supplies open/recv/close, all required; state is borrowed as the driver configuration, permitted to be NULL when the driver supports it. width and height are exact pixels (1–1920 each), no automatic rounding. The driver receives the chosen size at data Topen and must refuse different geometry. recv receives a preallocated tight RGBA8 buffer of width×height×4 bytes and a cancellation callback, and must fill the complete picture or report failure. close runs after all deferred use of its handle ends. The owned tree is returned or NULL on invalid arguments/allocation failure. The table and state must outlive the tree and all servers. No I/O, device admission or permission change occurs here.

## Example

```c
DvmCameraTree *tree = dvm_camera_tree_create(&driver, state, 640, 480);
if (!tree) return 1;
```

[Complete runnable example](../tests/camera_fixture.c) · [Header](../camera_tree.h) · [Implementation](../camera_tree.c)
