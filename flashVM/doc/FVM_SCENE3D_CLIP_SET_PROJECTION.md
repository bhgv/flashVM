# fvm_scene3d_clip_set_projection

[Русский](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [Guide](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) · [C89 tutorial](../examples/embedding/scene3d_projection/README.md)

## Set or clear a local camera

Validate then copy a complete camera into the managed clip state. No input pointer is stored. NULL clears an ordinary clip or restores the implicit default of Stage/document root. Successful publication requests redraw, but the rasterizer still uses affine geometry.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_projection(FVM_Context *context, FVM_Object *clip,
                                                   const FVM_Scene3DProjection *projection);
```

[Declaration](../include/flashvm/scene3d.h#L299) · [Implementation](../src/capi/scene3d_projection.cpp#L208)

FlashVM library, since 0.2514, C89 ABI; no graphics backend.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live context, owner thread only. |
| clip | Retained native clip or Stage in context. |
| projection | Borrowed finite settings or NULL to clear/reset. |

## Result and errors

`FVM_OK` publishes the complete snapshot. `FVM_INVALID_ARGUMENT` rejects invalid/foreign target or invalid camera. `FVM_OUT_OF_MEMORY` preserves the previous camera and pending redraw state. No partial assignment.

## Ownership, threads and example

Caller retains clip until return, then releases its own input whenever needed. Native barrier; no guest callback. Example: set center, change caller storage, read the unchanged stored center.

## See also

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) · [point projection](FVM_SCENE3D_PROJECT.md).
