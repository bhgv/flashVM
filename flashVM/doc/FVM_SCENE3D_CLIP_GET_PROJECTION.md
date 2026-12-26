# fvm_scene3d_clip_get_projection

[Русский](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) · [Guide](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) · [C89 tutorial](../examples/embedding/scene3d_projection/README.md)

## Read local camera settings

Copy the clip's own field of view and center and report its current surface width. No parent camera search. Stage and context document root have separate implicit default cameras. Other clips have no camera until explicitly assigned.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_projection(FVM_Context *context, FVM_Object *clip,
                                                   FVM_Scene3DProjection *out, double *width);
```

[Declaration](../include/flashvm/scene3d.h#L289) · [Implementation](../src/capi/scene3d_projection.cpp#L179)

FlashVM library, since 0.2514, C89 ABI; no graphics backend.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live context on its owning thread. |
| clip | Retained native clip or Stage belonging to context. |
| out | Writable caller-owned FVM_Scene3DProjection. |
| width | Writable double, distinct from out. |

## Result and errors

`FVM_OK` writes both outputs. `FVM_NOT_FOUND` means ordinary clip without local camera. `FVM_INVALID_ARGUMENT` rejects invalid/foreign clip, null arguments or corrupt settings; `FVM_OUT_OF_MEMORY` reports lookup allocation failure. On error both outputs are unchanged.

## Ownership, threads and example

Native barrier, no guest callback. Output survives context destruction; writing it does not change clip. See width and center policy in the attached AS3 reference.

## See also

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) · [point projection](FVM_SCENE3D_PROJECT.md).
