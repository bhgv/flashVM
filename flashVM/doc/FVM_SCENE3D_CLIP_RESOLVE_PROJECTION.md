# fvm_scene3d_clip_resolve_projection

[Русский](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) · [Guide](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) · [C89 tutorial](../examples/embedding/scene3d_projection/README.md)

## Resolve the nearest native camera

Walk the real native parent links, beginning with clip. Return the first local camera, including the implicit root or Stage camera. No conversion of coordinates between the camera owner's frame and the clip is performed.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_resolve_projection(FVM_Context *context, FVM_Object *clip,
                                                       FVM_Scene3DProjection *out, double *width);
```

[Declaration](../include/flashvm/scene3d.h#L311) · [Implementation](../src/capi/scene3d_projection.cpp#L270)

FlashVM library, since 0.2514, C89 ABI; no graphics backend.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live context, owner thread only. |
| clip | Retained native clip or Stage in context. |
| out | Writable caller-owned numeric record. |
| width | Writable double, nonoverlapping with out. |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) writes the resolved record and surface width. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means a detached chain without camera. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid/cyclic/overlong traversal or foreign clip. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) may report native lookup failure. Both outputs are unchanged on failure.

## Ownership, threads and example

Caller retains the initial clip; ancestor traversal uses native managed links and a barrier without script callbacks. Numeric outputs can outlive the context. To project a point, coordinate conversion and the world matrix must still be handled separately.

## See also

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.md) · [point projection](FVM_SCENE3D_PROJECT.md).

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization, bounds and hit testing are not yet enabled.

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
| `fvm_scene3d_clip_resolve_projection` | function | [include/flashvm/scene3d.h:311](../include/flashvm/scene3d.h#L311) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
