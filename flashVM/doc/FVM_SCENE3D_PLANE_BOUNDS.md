# fvm_scene3d_plane_bounds

[Русский](FVM_SCENE3D_PLANE_BOUNDS.ru.md) · [Guide](SCENE3D_MATH.md) · [C89 tutorial](../examples/embedding/scene3d_plane/README.md)

## Bound a visible local rectangle on Stage.

Project all four corners of a closed local rectangle. With the entire rectangle in front of the eye, linear fractional coordinates attain their extrema at the corners. All four must pass the visibility test. A rectangle crossing or numerically near the eye cannot be assigned a reliable finite unclipped extent by this operation.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_bounds(const FVM_Scene3DPlane *plane,
    const FVM_PathBounds *local, FVM_PathBounds *out);
```

[Declaration](../include/flashvm/scene3d.h#L427) · [Implementation](../src/capi/scene3d.cpp#L181) · [Plane structure](../include/flashvm/scene3d.h#L375)

Component: FlashVM library, C89 ABI, C++98 implementation, since 0.2517. Available without context or graphics backend, including minimal.defs. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `plane` | Non-null snapshot previously prepared and not modified. |
| `local` | Non-null finite FVM_PathBounds (x_min <= x_max, y_min <= y_max) in local pixels; zero width/height is allowed. |
| `out` | Non-null writable FVM_PathBounds in Stage pixels; may alias local. |

## Result and errors

FVM_OK on success. FVM_NOT_FOUND if every corner lies on/behind the eye. FVM_INVALID_ARGUMENT for invalid input, eye crossing, ambiguous near-eye values or overflow. All errors leave the result untouched. Failure preserves all outputs. Check the return code.

## Ownership, threads and lifetime

Inputs are borrowed only during the call; outputs belong to the caller. No context, allocation, GC, callback, event waits or retained pointer. Independent snapshots may be used concurrently; synchronize any shared storage mutations.

## Limits and example

These are bounds of a rectangle, not necessarily tight bounds of an arbitrary path, stroke, bitmap, mask or display subtree. No stage-edge clipping or near-plane polygon clipping yet. See the complete tutorial with build commands and checked output. [main.c](../examples/embedding/scene3d_plane/main.c)

## See also

[fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.md) · [fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.md).
