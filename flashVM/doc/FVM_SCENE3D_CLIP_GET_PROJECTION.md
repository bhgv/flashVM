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

[Declaration](../include/flashvm/scene3d.h#L289) · [Implementation](../src/capi/scene3d_projection.cpp#L191)

FlashVM library, since 0.2514, C89 ABI; no graphics backend.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live context on its owning thread. |
| clip | Retained native clip or Stage belonging to context. |
| out | Writable caller-owned [FVM_Scene3DProjection](../include/flashvm/scene3d.h#L39). |
| width | Writable double, distinct from out. |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) writes both outputs. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means ordinary clip without local camera. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid/foreign clip, null arguments or corrupt settings; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) reports lookup allocation failure. On error both outputs are unchanged.

## Ownership, threads and example

Native barrier, no guest callback. Output survives context destruction; writing it does not change clip. See width and center policy in the attached AS3 reference.

## See also

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) · [point projection](FVM_SCENE3D_PROJECT.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:289](../include/flashvm/scene3d.h#L289) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
