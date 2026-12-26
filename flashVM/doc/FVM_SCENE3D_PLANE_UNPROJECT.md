# fvm_scene3d_plane_unproject

[Русский](FVM_SCENE3D_PLANE_UNPROJECT.ru.md) · [Guide](SCENE3D_MATH.md) · [C89 tutorial](../examples/embedding/scene3d_plane/README.md)

## Intersect a Stage ray with the prepared local plane.

Substitute Stage x,y into U-x*depth=0 and V-y*depth=0. Normalize and solve the two linear equations, then validate the resulting local point using the same visibility test as plane_project. This does not require inversion of the entire 4x4 matrix.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_unproject(const FVM_Scene3DPlane *plane, double x, double y,
    double *out_x, double *out_y);
```

[Declaration](../include/flashvm/scene3d.h#L411) · [Implementation](../src/capi/scene3d.cpp#L169) · [Plane structure](../include/flashvm/scene3d.h#L375)

Component: FlashVM library, C89 ABI, C++98 implementation, since 0.2517. Available without context or graphics backend, including minimal.defs. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `plane` | Non-null snapshot previously prepared and not modified. |
| `x, y` | Finite Stage pixel coordinates. |
| `out_x, out_y` | Non-null distinct writable doubles for local pixels. |

## Result and errors

FVM_OK on success; FVM_INVALID_ARGUMENT for invalid data, coincident outputs, parallel/numerically singular rays or nonfinite/hidden intersections. Failure preserves all outputs. Check the return code.

## Ownership, threads and lifetime

Inputs are borrowed only during the call; outputs belong to the caller. No context, allocation, GC, callback, event waits or retained pointer. Independent snapshots may be used concurrently; synchronize any shared storage mutations.

## Limits and example

The returned point is on the infinite plane; a finite rectangle or shape requires separate containment testing. Rounding can differ from the original point API. See the complete tutorial with build commands and checked output. [main.c](../examples/embedding/scene3d_plane/main.c)

## See also

[fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.md) · [fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.md) · [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.md).
