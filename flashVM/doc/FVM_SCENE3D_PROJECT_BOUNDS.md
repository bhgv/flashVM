# fvm_scene3d_project_bounds

[Русский](FVM_SCENE3D_PROJECT_BOUNDS.ru.md) · [Prepared plane](FVM_SCENE3D_PLANE_PREPARE.md)

Forward-project a local z=0 rectangle. Unlike preparation for ray inversion, this permits a degenerate visible plane, including a projection onto a line.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project_bounds(const FVM_Scene3DMatrix *world,
                                      const FVM_Scene3DCamera *camera,
                                      const FVM_PathBounds *local, FVM_PathBounds *out);
```

[Declaration](../include/flashvm/scene3d.h#L457) · [Implementation](../src/capi/scene3d.cpp#L193) · [Test](../tests/avm2_scene3d_plane.cpp)

| Parameter | Contract |
|---|---|
| world | Finite column-major 4×4 matrix. |
| camera | Finite center and positive focal length. |
| local | Finite ordered local rectangle bounds. |
| out | Writable FVM_PathBounds; may alias local. |

FVM_OK means all corners are reliably in front of the eye; output is their AABB. FVM_NOT_FOUND: all corners behind or on the eye plane. FVM_INVALID_ARGUMENT: invalid numbers, matrix, camera or eye crossing/numerically unsafe projection. No output change on failure. No allocation, context or callbacks.

This bounds a rectangle; it is not viewport clipping or ray inversion. For repeated inverse queries use a prepared plane.

[Clip bounds](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md)
