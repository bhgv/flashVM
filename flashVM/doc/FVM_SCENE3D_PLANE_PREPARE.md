# fvm_scene3d_plane_prepare

[Русский](FVM_SCENE3D_PLANE_PREPARE.ru.md) · [Guide](SCENE3D_MATH.md) · [C89 tutorial](../examples/embedding/scene3d_plane/README.md)

## Prepare numeric projection rows for repeated plane queries.

From a finite local-to-world matrix and camera, select columns 0, 4 and 12 (local z=0). Row coefficients are U=X+camera.x*Z/focal, V=Y+camera.y*Z/focal, scaled_z=Z/focal, W. Stage coordinates are U/(W+scaled_z), V/(W+scaled_z). These are independent double coefficients; the source matrices use binary32. The preparation rejects a plane through the eye or collapsed screen area using the same area criterion as the original inverse point routine. A collapsed local Z axis is allowed.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_prepare(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, FVM_Scene3DPlane *out);
```

[Declaration](../include/flashvm/scene3d.h#L390) · [Implementation](../src/capi/scene3d.cpp#L142) · [Plane structure](../include/flashvm/scene3d.h#L375)

Component: FlashVM library, C89 ABI, C++98 implementation, since 0.2517. Available without context or graphics backend, including minimal.defs. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `world` | Non-null finite initialized local-to-world matrix. |
| `camera` | Non-null camera with finite x/y and positive finite focal distance in pixels. |
| `out` | Non-null writable FVM_Scene3DPlane, initialized on success. |

## Result and errors

FVM_OK on success; FVM_INVALID_ARGUMENT for invalid pointers, nonfinite coefficients/camera or result, collapsed projected area or a plane through the eye. Failure preserves all outputs. Check the return code.

## Ownership, threads and lifetime

Inputs are borrowed only during the call; outputs belong to the caller. No context, allocation, GC, callback, event waits or retained pointer. Independent snapshots may be used concurrently; synchronize any shared storage mutations.

## Limits and example

Do not modify the prepared rows; prepare again if world or camera changes. Preparation does not test a particular ray or point, or certify visibility of an entire object. See the complete tutorial with build commands and checked output. [main.c](../examples/embedding/scene3d_plane/main.c)

## See also

[fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.md) · [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.md).
